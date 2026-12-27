# MIPS Allegrex backend foundation

This directory contains bounds-checked MIPS32 instruction encoders and
explicit little-endian instruction serialization. It covers common R, signed-I,
unsigned-I, and J instruction formats.

It also contains an isolated ELF32 relocation primitive layer for the initial
PSP linker subset: `R_MIPS_32`, `R_MIPS_26`, `R_MIPS_HI16`,
`R_MIPS_LO16`, and `R_MIPS_PC16`. The implementation checks alignment,
jump-region constraints, branch displacement range, and preserves the original
word on failure. HI16 applies the carry adjustment required when its matching
LO16 is sign-extended.

The encoder, instruction-emitter, O32 call/frame emitters, relocation,
ELF32 writer, and ABI layout tests run from
`make test` and in the GCC/Clang CI matrix. The O32 helpers describe the four
argument registers, caller argument home area, stack argument offsets, and
8-byte stack-frame alignment. They are not yet connected to TinyCC's
function lowering, register allocation, or the complete ABI.

A checked integer instruction emitter is now present in `mips-codegen.c`.
It emits common O32 integer arithmetic/logical operations, immediate
operations, loads/stores, conditional branches with checked PC-relative
displacements, direct jumps, and register-indirect calls/returns. It writes
through a bounded little-endian code buffer and leaves the cursor unchanged
when an instruction cannot be encoded. Tests cover encodings, branch offsets,
invalid registers/immediates, and buffer exhaustion.


A separate `mips-call.c` helper implements a deliberately simple non-PIC O32
call sequence: it stores arguments 4+ into the caller's stack argument area,
copies the first four word arguments into `$a0-$a3`, then emits `jalr $ra,$t9`
and a delay-slot NOP. It rejects source registers `$a0-$a3` to avoid parallel
move scheduling, and checks buffer capacity and stack-offset limits before
emission. The caller is responsible for reserving outgoing stack space.
This is an isolated call emitter, not yet connected to the compiler's AST or
register allocator.

The initial ELF32 MIPS relocatable-object writer is now present in
`mips-elf32.c`. It emits a little-endian `ET_REL` object with `.text`,
`.rel.text`, `.symtab`, `.strtab` and `.shstrtab`; supports undefined
and `.text`-defined GLOBAL/WEAK symbols; and writes the initial standard
`R_MIPS_32`, `R_MIPS_26`, `R_MIPS_HI16`, `R_MIPS_LO16` and
`R_MIPS_PC16` relocation records. Its API is independently unit-tested,
including sizing, relocation indexing and malformed inputs. It does not yet
write compound MIPS relocation fields or integrate with TinyCC's linker.

This is **not yet an integrated TinyCC backend**: these sources are not wired
into libtcc's target code-generation or ELF writer paths. There is no MIPS
register allocator or instruction selector, complete assembler, full O32 ABI integration,
general ELF object writer/linker, Allegrex VFPU support, or PSP PRX metadata
writer. The isolated primitives are tested, but `make tcc-psp` and
`make tcc-psp-prx` correctly remain fail-closed until those pieces exist.

The encoder emits instruction bytes little-endian as required by PSP MIPS ELF.

A first single-text-section PSP linker is now present in `mips-psp-link.c`.
It rebases defined `.text` symbols at a configured PSP load address, resolves
undefined symbols through an explicit caller callback, applies the initial
absolute/jump/branch relocations, pairs HI16/LO16 relocations for the same
symbol, and emits the resulting RX-only PSP ELF32 executable through the
existing checked image writer. The test links a local jump target and runs the
independent ELF verifier. It deliberately does not parse arbitrary ET_REL
files, lay out multiple input sections or objects, link SDK archives, create
data/BSS, synthesize startup code, or emit PRX metadata. It remains a standalone
linker component, not the TinyCC command-line/linker integration.
