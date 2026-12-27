# Rewrite architecture

This project is a source-level rewrite of both upstream codebases. Upstream is
a reference and bootstrap source, not a compatibility boundary.

## Repositories and ownership

- `vendor/pokeemerald` is the game source baseline. Game-specific changes
  belong in the game tree: build orchestration, compiler flags, runtime/startup
  integration, linker script, and ROM validation.
- `vendor/tcc` is the compiler source baseline. Compiler changes belong in
  TinyCC source files and its own tests/build configuration. Do not maintain a
  patch queue or apply generated diffs at build time.
- The integration repository owns reproducible bootstrap scripts, cross-repo
  conformance tests, and the pinned source revisions used by a release.

## Target contract

The first supported target is the Game Boy Advance ARM7TDMI:

- CPU: ARM7TDMI, ARMv4T.
- Code generation: Thumb-1 for ordinary C functions, with explicit ARM-state
  support only where required by startup/runtime code.
- Calling convention: the exact APCS/GNU convention selected by the game's
  `-mabi=apcs-gnu` flags, verified against reference objects emitted by the
  matching `arm-none-eabi-gcc`. Do not conflate this calling convention with
  ELF EABI metadata or assume another ARM ABI is interchangeable.
- Object format: ELF32 little-endian `EM_ARM`, with the correct ARM ELF flags,
  attributes, Thumb function symbols, mapping symbols, and relocations for the
  selected assembler/linker.
- Floating point: software floating point; no FPA or VFP instructions and no
  VFP register argument convention.
- Object format: ELF32 little-endian ARM with correct Thumb function symbols,
  mapping symbols, relocations, and interworking semantics.
- Link: GNU-compatible ELF objects and the game's linker script. The linker
  remains a separate tool initially; compiler and assembler output must agree
  on relocations and symbol state.

The ABI wording above is a contract to verify against the exact pret build
configuration, not permission to assume that all ARM EABI/APCS variants are
interchangeable. The compiler must be compared with reference objects emitted
by the configured `arm-none-eabi-gcc`.

## Implementation sequence

1. Capture the exact upstream game build commands, preprocessor defines,
   linker inputs, and GCC reference object metadata.
2. Add a GBA target profile to TinyCC's target configuration and option
   parsing. Unsupported flags must be implemented or rejected, never ignored.
3. Implement ARMv4T Thumb-1 instruction selection/encoding, branch and literal
   pool handling, Thumb relocations, and ARM/Thumb interworking.
4. Implement and test the required soft-float operations and calling
   convention. No floating point operation may silently use VFP/FPA.
5. Provide a compiler-driver interface usable by the game's actual build
   rules, including dependency generation and assembler/linker handoff.
6. Modify the game build system to consume the compiler and verify every
   translation unit, link, ROM checksum, and emulator boot.

## Conformance gates

- Compiler tests: integer/floating arguments and returns, structs, varargs,
  stack frames, register preservation, volatile/MMIO access, switch tables,
  signed/unsigned division, 64-bit arithmetic, and helper calls.
- ISA tests: disassemble every generated function and reject instructions
  newer than ARMv4T/Thumb-1.
- Object tests: inspect ELF flags, symbol types, mapping symbols, and all
  relocations; link mixed ARM/Thumb test objects.
- Integration tests: clean shallow bootstrap, full modern ROM build, expected
  ROM size/hash, and emulator boot to the title screen.

## Non-goals

- Do not label ARM-state smoke tests as Thumb support.
- Do not silently fall back to GCC for game C compilation.
- Do not claim a successful ROM build from object compilation alone.
