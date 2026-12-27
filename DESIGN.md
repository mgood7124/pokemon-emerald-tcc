# Rewrite architecture

This project is a source-level rewrite of both upstream codebases. Upstream is
a reference and bootstrap source, not a compatibility boundary.

## Repositories and ownership

- `vendor/pokeemerald` is the pristine, unmodified source baseline.
- `work/pokeemerald-tcc` is recreated from the baseline and receives all
  game-side compiler/build changes. The copy operation refuses a dirty
  baseline, so upstream is never rewritten in place.
- Game-specific changes belong in that working copy: build orchestration,
  compiler flags, runtime/startup integration, linker script, and ROM checks.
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
6. Build the pristine source with its original GCC toolchain and record a
   SHA-256 manifest including source commit and compiler/binutils versions.
7. Recreate the separate modified Emerald tree, compile with TinyCC, and
   require the output ROM hash to match the pristine reference.
8. Verify emitted Thumb assembly with a strict disassembler and Unicorn
   execution harness; boot the complete ROM in source-built mGBA.

## Conformance gates

- Compiler tests: integer/floating arguments and returns, structs, varargs,
  stack frames, register preservation, volatile/MMIO access, switch tables,
  signed/unsigned division, 64-bit arithmetic, and helper calls.
- ISA tests: disassemble every generated function and reject instructions
  newer than ARMv4T/Thumb-1.
- Object tests: inspect ELF flags, symbol types, mapping symbols, and all
  relocations; link mixed ARM/Thumb test objects.
- Integration tests: clean shallow bootstrap, unchanged pristine source,
  full modern ROM build, recorded baseline SHA-256 match, Unicorn assembly
  execution, and mGBA boot to the title screen.

## Non-goals

- Do not label ARM-state smoke tests as Thumb support.
- Do not silently fall back to GCC for game C compilation.
- Do not claim a successful ROM build from object compilation alone.
