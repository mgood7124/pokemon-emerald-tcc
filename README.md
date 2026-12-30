# Pokémon Emerald with TinyCC

This repository is being developed into a self-contained, offline-buildable TCC toolchain for Pokémon Emerald.

## Vendored TinyCC source

The complete tracked source tree from `zhyingkun/TinyCC` is included at `vendor/tcc`, pinned to commit `8c2bf2a85174cdc7360a9ba799821f4e617f09b4` (TinyCC 0.9.27). The original `tcc/etc/COPYING` and `tcc/etc/RELICENSING` files are preserved, along with source-level notices. See `vendor/tcc/UPSTREAM-REVISION`.

The selected fork originally omitted its ARM backend. The repository now carries `arm-gen.c`, `arm-link.c`, `arm-asm.c`, and `arm-tok.h` from official TinyCC 0.9.28rc, with source provenance recorded in `vendor/tcc/libtcc/src/ARM-BACKEND-PROVENANCE.md`. This is a compatibility port against the pinned 0.9.27 core. CI now builds the ARM-target TCC driver and verifies C compilation, integrated ARM assembly, and static ARM ELF linking. The CMake files select TCC's code-generation CPU and output OS independently from the host compiler platform (`TCC_TARGET=X86_64|I386|ARM`, `TCC_TARGET_OS=ELF|MACHO|PE`). The imported upstream backend emits ARM-state code, not Thumb-1. A separate, range-checked Thumb-1 instruction encoder foundation now exists in `libtcc/src/thumb1-encode.c`; it is built as `tcc-thumb1-encoder` and covered by `make thumb1-test`. It is not yet connected to C code generation, inline assembly parsing, mode-aware ELF symbols/relocations, or ARM/Thumb interworking. The default native build compiles the `tcc` executable and `libtcc`; the host runtime archive and demo targets are optional and disabled during bootstrap.

## Source policy

- `vendor/tcc`: complete pinned TinyCC source, committed locally.
- `pokeemerald`: intended pristine upstream pret/pokeemerald source tree; it is not yet present in this repository.
- `work/pokeemerald-tcc`: separate working copy for Emerald integration and modifications.

Setup and CMake configuration do not clone or download either source tree. `make setup` checks for the local pristine `pokeemerald` directory and bootstraps TCC; it fails clearly if the game source is absent. The game source/assets have not been copied into this repository yet.

## Native TCC bootstrap

An installed host compiler is permitted only to build the native TCC executable. This is not TCC self-hosting and does not make the host compiler part of the Emerald production toolchain.

```sh
BOOTSTRAP_CC=clang make tcc-bootstrap
# or
BOOTSTRAP_CC=gcc make tcc-bootstrap

# Build a native TCC driver that emits 32-bit ARM-state ELF objects
BOOTSTRAP_CC=clang make tcc-arm
```

CMake builds and installs native TCC under `build/tcc-bootstrap`. The native compiler is intended to run on the host; the x86-64 backend macro in this fork selects the code-generation target and does not require an x86-64 host CPU. Termux/aarch64 compatibility still needs an actual build test and may require host-specific fixes.

`make tcc-arm` uses the same host compiler only to build a native TCC executable configured for the ARM target. The current smoke test covers ARM-state C compilation, ARM assembly, and static ELF linking. It does not yet generate Thumb-1 code. The standalone Thumb-1 encoder library is a tested primitive set, not a usable compiler target.

The bootstrap compiler is never permitted to compile, assemble, or link Emerald target objects.

## Emerald production build

`make tcc-modern` first builds the ARM-state TCC driver, then intentionally fails closed until Thumb-1 code generation, the Emerald ABI, complete assembly, the GBA runtime, linker layout, and direct ROM image generation are implemented. No external compiler, GNU assembler/linker, archive tool, objcopy, devkitARM, or AGBCC may participate in production ROM creation.

TinyCC remains a fast, non-optimizing compiler. The priority is correct code generation and a complete GBA toolchain, not expensive optimization passes.

## Verification

External tools and emulators may be used as independent verification oracles after TCC has emitted artifacts. The pristine upstream `rom.sha1` applies only to the original unmodified source/build; it must not be used to validate a modified ROM. The existing Clang modern ROM/ELF/map artifacts are a comparison baseline, not a production dependency.

See [ROM and emulator validation](docs/ROM-AND-EMULATOR-VALIDATION.md).


## Sony PSP targets (in development)

The PSP is a separate target and does not share the GBA ARM backend. The intended CPU target is little-endian MIPS Allegrex using the PSP's MIPS32/O32 conventions. A normal PSP executable is an ELF32 little-endian MIPS executable; a plain PRX is a PSP-specific relocatable ELF module (ELF type `0xFFA0`) with PSP relocation and module metadata. A signed/encrypted `~PSP` wrapper and EBOOT.PBP packaging are separate formats/stages.

An initial MIPS32/Allegrex backend foundation now exists at `vendor/tcc/libtcc/src/mips/`: instruction encoding, O32 ABI/frame/call/parameter/return helpers, relocation primitives, an ELF32 `ET_REL` writer, and a PSP ELF32 `ET_EXEC` layout writer. CMake builds these components together as the `tcc-mips-psp-backend` static library by default; `make tcc-psp-backend` builds that library explicitly. `make test` runs the standalone unit tests, and CI compiles/runs them with both GCC and Clang. The library is now part of the TinyCC source build, but it is **not yet wired into libtcc's C compiler/code-generation/linker pipeline** and does not make the PSP target usable. The current TinyCC source still has no integrated MIPS code generator, so `make tcc-psp` and `make tcc-psp-prx` deliberately fail closed. The ARM code generator must never be selected as a substitute. The PSP implementation still needs:
- MIPS Allegrex instruction selection, register/ABI handling, delay-slot behavior, and integrated MIPS assembler.
- MIPS ELF32 relocations, PSP-specific import/export/NID tables, module-info records, and PSP PRX relocation sections.
- TCC-native ELF executable layout and a TCC-native plain PRX writer. Encrypted `~PSP` output is explicitly outside the initial plain ELF/PRX milestone.
- Target runtime/compiler helper routines built by TCC itself.

`scripts/verify-psp-artifact.py` is an independent format gate for completed artifacts. It checks ELF32/little-endian identity, EM_MIPS, executable-vs-PRX ELF type, program-header bounds, and PRX load-segment alignment. It is a verifier only; it does not create or repair ELF/PRX files. Run it with `make verify-psp-artifact PSP_ARTIFACT=path/to/file.elf PSP_ARTIFACT_KIND=elf` or `PSP_ARTIFACT_KIND=prx`.

Format references: [PSPSDK psp-prxgen](https://github.com/pspdev/pspsdk/blob/master/tools/psp-prxgen.c), [PSP PRX format](https://www.psdevwiki.com/psp/index.php?title=PRX_File_Format), and [PSP PRX module overview](https://reverseengineering.wiki/index.php/Format:PRX_%28PSP_module%29).


## Default build target

The default `make` / `make all` target is `tcc-emerald-objects`. It builds the
ARM-target TCC executable, prepares the upstream asset/preprocessor tools and
generated sources, then builds the complete upstream object graph. Every C
translation unit is preprocessed and compiled by TCC; hand-written assembly,
generated data assembly, and MIDI objects use their upstream build rules.
This is a full object-build milestone, not yet a ROM build: TCC currently emits
ARM-state C objects while Emerald's modern source and linker layout require
Thumb-1 code and the associated interworking ABI. The final ROM link and
header/ROM packaging are not run by this target.

Prepare the source trees once (the working copy is preserved between builds):

```sh
# Add the reviewed pristine pret/pokeemerald checkout under pokeemerald/
make emerald-copy
make
```

For a forced rebuild using TinyCC's lightweight `-O1` mode, run:

```sh
make optimized -j4
```

The optimized target forces recompilation so existing default-mode objects
cannot silently be reused. TinyCC remains deliberately quick and does not
provide the aggressive optimization pipeline of GCC or Clang; `-O1` only
enables the optimization level supported by this TinyCC build.

If the working copy already exists, simply run `make`; do not rerun
`make emerald-copy` after modifying the working tree because that command
recreates the copy from the pristine baseline.

## Fast TCC Emerald C iteration (experimental)

When a pristine source checkout is available at `pokeemerald/`, create the
separate working copy and build the native ARM-target TCC driver:

```sh
make emerald-copy
make tcc-arm
make tcc-emerald-objects JOBS=4
```

The last target compiles only the game's C translation units into
`work/pokeemerald-tcc/build/modern/src`. It bypasses the upstream GCC
`cc1` pipe and uses TCC preprocessing, code generation, integrated assembly,
and ELF object emission. The upstream asset preprocessor is retained because
it performs game-specific character-map and generated-asset substitutions.
This is intentionally an early iteration path: the imported ARM backend emits
ARM-state objects, not the Thumb-1 code required for a normal Emerald ROM.
It does not link or package a ROM, and it must not be treated as a successful
production build. Unsupported source constructs and ABI gaps should be fixed
in TinyCC and covered by small compiler tests before broadening the build.


## Clang optimized comparison build

`make clang-optimized` builds the separate Emerald working tree with Clang, `-O2 -mcpu=arm7tdmi -mthumb`. This is a comparison/reference build only; it does not replace the default TCC build or satisfy the requirement that TCC itself compile Emerald. The working tree must first be created with `make emerald-copy`. Set `JOBS` to control parallelism.

## Thumb-1 backend progress

The vendored backend now includes a separately built ARMv4T Thumb-1 encoder library. Its covered instruction families include immediate MOV/ADD/SUB, register and immediate ADD/SUB, low-register ALU operations, immediate shifts, high-register ADD/CMP/MOV, CMP immediate, BX, PUSH/POP, conditional and unconditional branches, two-halfword BL, PC-relative literal loads and ADR, and immediate byte/halfword/word loads and stores. Encoders validate register, alignment, and displacement ranges and reject unsupported encodings rather than silently truncating operands. Run `make thumb1-test` or `make test` to exercise the encodings.

This is deliberately not advertised as complete Thumb support yet. Full GBA support still requires integrating these encoders into TCC's register allocator/code generator, emitting Thumb prologues/epilogues and branch fixups, adding literal-pool management, supporting Thumb inline assembly, tracking the Thumb bit in symbols, implementing ARM/Thumb call veneers and ELF relocations, and validating the ARM7TDMI AAPCS/soft-float ABI. Until those pieces and end-to-end disassembly/runtime tests exist, the existing ARM-state C compiler remains the only compiler backend exposed by `make tcc-arm`.
