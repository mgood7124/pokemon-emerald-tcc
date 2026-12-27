# TinyCC ARM7TDMI / Thumb work

The upstream TinyCC ARM backend is an ARM-state backend. The pokeemerald
modern configuration compiles C with:

- `-mthumb`
- `-mthumb-interwork`
- `-mabi=apcs-gnu`
- `-mtune=arm7tdmi`
- `-march=armv4t`

It then assembles the compiler output with GNU ARM binutils and links with the
modern linker script.

A real integration needs, at minimum:

1. ARMv4T Thumb instruction selection and encoding in TinyCC's ARM code
   generator, including branches, literal pools, relocations, calls, and
   interworking veneers where needed.
2. Correct APCS/GNU soft-float ABI handling, register preservation, stack
   alignment, argument passing, and function return conventions. The existing
   TinyCC cross targets named `arm-fpa` and `arm` select FPA and VFP ABI
   variants; neither is a valid substitute for the GBA soft-float ABI.
3. A compiler-driver mode that accepts the preprocessed source and flags used
   by pokeemerald, emits assembler on stdout or to the requested output, and
   preserves the expected diagnostics and exit status.
4. A test suite that compiles representative C constructs, assembles and links
   the output, checks disassembly for ARMv4T-only instructions, and runs ROM
   build and checksum / emulator smoke tests.

Do not mark the compiler compatible until these tests pass. The repository's
`make tcc-arm` target currently smoke-tests only ARM-state object generation;
it does not test Thumb code, the GBA ABI, or ROM compatibility. ARM-state
output is not a substitute for Thumb output in this project.
