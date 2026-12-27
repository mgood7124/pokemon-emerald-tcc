# Thumb-1 backend bring-up status

The ARM target currently emits ARM-state instructions from
`libtcc/src/arm-gen.c`. The Thumb-1 encoder and the small code-emission
layer are separately buildable and tested; **they are not yet selected by
the C compiler**, and passing `-mthumb` must not be assumed to produce
Thumb code.

## First executable code-generation slice

`thumb1-codegen.c` composes the validated instruction encoders into complete
little-endian instruction streams for two leaf-function shapes:

- return an 8-bit immediate in r0;
- return an existing low register in r0.

Both sequences terminate with `BX LR`, so the return uses ARMv4T interworking
semantics. The test checks exact machine-code bytes and rejects invalid
registers, immediates, and undersized output buffers.

## Remaining integration work

This is intentionally a narrow backend slice, not a claim of general Thumb
C compilation. The next stages are:

1. Add an explicit ARM/Thumb code-generation mode to TCC state and command-line
   option handling, with target-feature validation.
2. Route function entry/exit and register allocation through a mode-aware
   emitter; preserve AAPCS/ARM EABI stack alignment and callee-saved registers.
3. Add Thumb-1 lowering for arithmetic, comparisons, memory accesses, calls,
   and compiler-generated helper calls.
4. Add mode-aware local branch fixups, literal pools, ELF Thumb symbol
   tagging, and relocation tests. The existing ARM linker already contains
   some Thumb relocation handling, but that alone does not make compiler
   output Thumb-capable.
5. Add end-to-end C compilation tests that inspect ELF attributes, symbol
   state bits, and disassembly, then run representative output in an ARMv4T
   emulator.

The standalone encoder/codegen tests are useful fast checks while those
larger pieces are implemented. They do not replace a real compiler-pipeline
test.

## Explicit compiler mode handling

The ARM target now recognizes `-mthumb` and `-marm`. Until the ARM C
backend has mode-aware instruction emission, a compile that reaches function
code generation with `-mthumb` fails with a specific diagnostic instead of
silently emitting ARM-state instructions under a Thumb request. This is a
deliberate safety guard, not a claim that the C backend is already Thumb
capable. `-marm` selects the existing ARM-state backend.
