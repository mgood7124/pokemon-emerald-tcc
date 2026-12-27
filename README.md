# Pokémon Emerald with TinyCC

This repository is being developed into a self-contained, offline-buildable TCC toolchain for Pokémon Emerald.

## Source policy

The source trees are intended to be committed directly into this repository:

- `vendor/tcc`: pinned `zhyingkun/TinyCC`, revision `8c2bf2a85174cdc7360a9ba799821f4e617f09b4`.
- `pokeemerald`: pristine upstream pret/pokeemerald source.
- `work/pokeemerald-tcc`: separate working copy for integration and game modifications.

Setup and CMake configuration do not clone or download either source tree. Run `make setup` only after the source trees have been reviewed and checked in. The selected TinyCC fork currently omits a root licence file; its source is not vendored until its redistribution licence and provenance are verified.

## Native TCC bootstrap

An installed host compiler is permitted only to build the native TCC executable. This is not TCC self-hosting and does not make the host compiler part of the Emerald production toolchain.

```sh
BOOTSTRAP_CC=clang make tcc-bootstrap
# or
BOOTSTRAP_CC=gcc make tcc-bootstrap
```

CMake builds and installs native TCC under `build/tcc-bootstrap`. The bootstrap compiler is never permitted to compile, assemble, or link Emerald target objects.

The selected fork's CMake files currently hard-code x86-64 host target definitions and omit Android/aarch64 host support. That must be corrected when the fork is imported; this is a known Termux blocker, not a supported build claim.

## Emerald production build

`make tcc-modern` intentionally fails closed until TCC can preprocess, compile ARM7TDMI ARM/Thumb-1, assemble the project's sources, link the required ELF/sections/relocations, provide the runtime, and emit the final GBA image itself. No external compiler, GNU assembler/linker, archive tool, objcopy, devkitARM, or AGBCC may participate in production ROM creation.

TinyCC remains a fast, non-optimizing compiler. The priority is correct code generation and a complete GBA toolchain, not expensive optimization passes.

## Verification

External tools and emulators may be used as independent verification oracles after TCC has emitted artifacts. The pristine upstream `rom.sha1` applies only to the original unmodified source/build; it must not be used to validate a modified ROM. The existing Clang modern ROM/ELF/map artifacts are a comparison baseline, not a production dependency.

See [ROM and emulator validation](docs/ROM-AND-EMULATOR-VALIDATION.md).
