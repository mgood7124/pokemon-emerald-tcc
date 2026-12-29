# Thumb-1 backend bring-up status

The ARM target currently emits ARM-state instructions from
`libtcc/src/arm-gen.c`. The Thumb-1 encoder and small code-emission layer
are separately buildable and tested; **they are not yet selected by the C
compiler**, and passing `-mthumb` must not be assumed to produce Thumb code.

## Executable code-generation slices

`thumb1-codegen.c` composes validated instruction encoders into complete
little-endian instruction streams for these leaf-function shapes:

- return an 8-bit immediate in r0, or any 32-bit constant via an inline
  aligned PC-relative literal load when MOVS cannot encode the value;
- return an existing low register in r0;
- return the sum of two 8-bit immediates in r0;
- add the first two AAPCS integer arguments (`r0 += r1`) and return in `r0`;
- lower two-argument ADD, SUB, AND, EOR, ORR, MUL, and BIC operations;
- compare the first two AAPCS arguments, or compare r0 with an imm8 constant, using any Thumb condition code (EQ through LE) and return 0/1 using a local conditional branch;
- perform indexed byte, halfword, and word loads (including signed byte/halfword loads) using AAPCS base/offset arguments;
- perform indexed byte, halfword, and word stores using AAPCS base/offset/value arguments, returning the stored value;
- lower variable LSL, LSR, ASR and ROR operations on the first two AAPCS arguments;
- lower unary NEG and MVN operations on r0.

The immediate arithmetic sequence is `MOV r0, #lhs; ADD r0, #rhs; BX LR`.
The two-argument addition uses the Thumb-1 three-register ADD format
(`ADD r0, r0, r1; BX LR`); the standalone ALU opcode field is not used for
addition. The binary-operation helper also lowers SUB, AND, EOR, ORR, MUL,
and BIC. All use the AAPCS integer argument registers. Each
instruction is ARMv4T Thumb-1, and the return uses interworking semantics.
Tests compare exact machine-code bytes and reject invalid operands and
undersized buffers.

## AAPCS frame primitives

The standalone codegen layer now emits Thumb-1 prologue/epilogue pairs: it
saves a caller-selected low-register mask plus LR, restores through PC, and
adds local-stack padding so the total saved-register plus local-frame size is
8-byte aligned. Frames larger than the 508-byte immediate range are split into
multiple legal Thumb-1 SP adjustments, with subtraction and restoration emitted
in opposite order. Frame-size overflow and insufficient output capacity are
rejected before writing. These are tested primitives,
not yet wired into compiler function generation.

## Remaining integration work

This is intentionally a narrow backend slice, not general Thumb C compilation.
The next stages are:

1. Route the compiler's expression lowering through a mode-aware emitter and
   define a Thumb register allocation policy.
2. Implement function entry/exit, stack frames, callee-saved registers, and
   AAPCS/ARM EABI stack alignment.
3. Add Thumb-1 lowering for general arithmetic, comparisons, memory accesses,
   calls, and compiler-generated helper calls.
4. Complete literal-pool placement, ELF Thumb symbol tagging, and relocation tests.
   The standalone codegen layer now supports deferred LDR literal pool
   placement: it emits a load placeholder, then appends a word-aligned pool
   entry and patches the instruction after code layout. The resolver batches multiple pending loads into one branch-protected
   pool, deduplicates equal constants, inserts a NOP for alignment when needed,
   and rejects out-of-range/capacity failures atomically.
   The lower-level LDR literal and ADR patchers apply Thumb's aligned PC base
   and reject invalid targets.
   The codegen layer also exposes a general framed-call composer. It accepts a
caller-selected low-register save mask and local byte count, then emits the
validated aligned prologue, deferred BL, and matching epilogue as one
transaction. Invalid frames and insufficient buffers are rejected.

The codegen layer now includes an AAPCS-aligned non-leaf call-wrapper
primitive (`PUSH {r4,lr}; BL target; POP {r4,pc}`), preserving the link
register and the callee-saved r4 while keeping the stack 8-byte aligned at
the call. Its BL is resolved through the same deferred call-fixup API.
It also has label binding plus deferred forward/backward
   conditional and unconditional branch fixups, plus two-halfword ARMv4T BL call fixups; these are still not wired
   into `arm-gen.c` or the compiler's branch-list representation. Existing
   ARM linker support for some Thumb relocations does not make compiler
   output Thumb-capable. The legacy ARMv4T `R_ARM_THM_PC22` path now creates
   a Thumb-to-ARM call veneer for defined ARM-state targets (`BX PC; NOP;
   B target`). The original Thumb BL establishes a Thumb return address in
   LR, allowing the ARM callee to return through `BX LR`. This is call-only:
   ARMv4T has no BLX instruction, and a plain Thumb branch cannot safely
   enter ARM state.
5. Add end-to-end C compilation tests that inspect ELF attributes, symbol
   state bits, and disassembly, then run representative output in an ARMv4T
   emulator.

## Explicit compiler mode handling

The ARM target recognizes `-mthumb` and `-marm`. Until the ARM C backend
has mode-aware instruction emission, a compile that reaches function code
generation with `-mthumb` fails with a specific diagnostic instead of
silently emitting ARM-state instructions under a Thumb request. This is a
safety guard, not a claim that the C backend is Thumb-capable. `-marm`
selects the existing ARM-state backend.

The codegen layer now composes the frame and SP-relative access primitives
into a complete stack-local round-trip leaf (thumb1_codegen_return_local_word_arg):
it saves the incoming r0 argument to a four-byte local slot, reloads it, and
returns it while restoring LR and SP. Exact instruction bytes and short-buffer
rejection are covered by the codegen tests. This is a useful integration seam
for local-variable lowering, but remains a standalone emitter rather than a
C-compiler backend path.

A second composition now spills both AAPCS integer arguments into distinct
stack-local slots, reloads them into r0/r1, adds them, and returns the result
(thumb1_codegen_return_local_sum_args). Tests assert the exact 24-byte
Thumb-1 sequence, including 8-byte stack alignment and the alignment padding
required by the two-word local frame.


### Stack-local binary operation lowering

The standalone Thumb-1 codegen layer now has `thumb1_codegen_return_local_binary_args()`. It spills both AAPCS integer arguments into separate aligned stack slots, reloads them, emits one of ADD, SUB, AND, EOR, ORR, MUL, or BIC, then restores the frame and returns. The existing local-sum helper is retained as the ADD specialization. Tests compare the emitted ALU opcode against the corresponding direct-argument lowering for all seven operations and cover invalid operation/capacity rejection. This remains a standalone backend bring-up primitive; it does not enable `-mthumb` C compilation or claim full Emerald compatibility.


### Stack-local unary operation lowering

Added `thumb1_codegen_return_local_unary_arg()` for one-argument stack-local lowering. It spills r0, reloads it, applies NEG or MVN, and restores the aligned frame. Tests compare the operation encoding with the direct unary helper and cover invalid operations and undersized buffers. This remains a standalone ARMv4T Thumb-1 code-generation primitive, not full TCC Thumb C backend integration.


### Stack-local variable shift lowering

Extended `thumb1_codegen_return_local_binary_args()` to support operation
codes 7..10 for variable LSL, LSR, ASR, and ROR. The helper spills both
AAPCS arguments to aligned local slots, reloads them, applies the selected
Thumb-1 shift, and restores the frame. Tests compare each stack-local opcode
with the direct two-argument shift lowering and retain invalid-operation and
short-buffer checks. This is still a standalone codegen composition primitive;
it does not enable `-mthumb` C compilation.


### Exact-capacity local binary lowering

Tightened the local binary-operation helper's minimum output capacity to its
actual 18-byte instruction sequence. An exact-size destination now succeeds;
a 17-byte destination still fails without being treated as a valid complete
function. This removes an unnecessary six-byte over-allocation requirement
for callers composing small Thumb leaf functions.
