# Pokémon Emerald with TinyCC

This repository is being developed into a self-contained, offline-buildable TCC toolchain for Pokémon Emerald.

## Vendored TinyCC source

The complete tracked source tree from `zhyingkun/TinyCC` is included at `vendor/tcc`, pinned to commit `8c2bf2a85174cdc7360a9ba799821f4e617f09b4` (TinyCC 0.9.27). The original `tcc/etc/COPYING` and `tcc/etc/RELICENSING` files are preserved, along with source-level notices. See `vendor/tcc/UPSTREAM-REVISION`.

The selected fork originally omitted its ARM backend. The repository now carries `arm-gen.c`, `arm-link.c`, `arm-asm.c`, and `arm-tok.h` from official TinyCC 0.9.28rc, with source provenance recorded in `vendor/tcc/libtcc/src/ARM-BACKEND-PROVENANCE.md`. This is a compatibility port against the pinned 0.9.27 core. CI now builds the ARM-target TCC driver and verifies C compilation, integrated ARM assembly, and static ARM ELF linking. The CMake files select TCC's code-generation CPU and output OS independently from the host compiler platform (`TCC_TARGET=X86_64|I386|ARM`, `TCC_TARGET_OS=ELF|MACHO|PE`). The imported upstream backend emits ARM-state code, not Thumb-1. The default native build compiles the `tcc` executable and `libtcc`; the host runtime archive and demo targets are optional and disabled during bootstrap.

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

`make tcc-arm` uses the same host compiler only to build a native TCC executable configured for the ARM target. The current smoke test covers ARM-state C compilation, ARM assembly, and static ELF linking. It does not yet generate Thumb-1 code.

The bootstrap compiler is never permitted to compile, assemble, or link Emerald target objects.

## Emerald production build

`make tcc-modern` intentionally fails closed until TCC can preprocess, compile ARM7TDMI ARM/Thumb-1, assemble the project's sources, link the required ELF sections and relocations, provide the GBA runtime, and emit the final GBA image itself. No external compiler, GNU assembler/linker, archive tool, objcopy, devkitARM, or AGBCC may participate in production ROM creation.

TinyCC remains a fast, non-optimizing compiler. The priority is correct code generation and a complete GBA toolchain, not expensive optimization passes.

## Verification

External tools and emulators may be used as independent verification oracles after TCC has emitted artifacts. The pristine upstream `rom.sha1` applies only to the original unmodified source/build; it must not be used to validate a modified ROM. The existing Clang modern ROM/ELF/map artifacts are a comparison baseline, not a production dependency.

See [ROM and emulator validation](docs/ROM-AND-EMULATOR-VALIDATION.md).
