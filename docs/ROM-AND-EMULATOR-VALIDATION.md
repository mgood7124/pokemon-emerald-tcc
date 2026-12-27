# ROM verification and emulator validation

## Source and bootstrap policy

Both TinyCC and pristine pokeemerald source are intended to be checked into this repository. `make setup` and CMake configuration are offline-only: they validate local source directories and never clone or fetch source.

The selected TinyCC fork is pinned to `zhyingkun/TinyCC` commit `8c2bf2a85174cdc7360a9ba799821f4e617f09b4`. Its root tree lacks a LICENSE/COPYING file, so source vendoring is pending licence verification. The fork's CMake build also hard-codes x86-64 host definitions; Android/aarch64 Termux support remains an explicit porting task.

A host compiler is allowed only to bootstrap the native TCC executable:

```sh
BOOTSTRAP_CC=clang make tcc-bootstrap
```

CMake performs the native host build. The host compiler must never compile, assemble, or link Emerald production objects.

## TCC production ROM requirements

TCC must perform preprocessing, C compilation, assembly, linking, and final GBA ROM image generation. GCC, Clang, GNU binutils, devkitARM, AGBCC, and other external toolchains are forbidden in the production path.

`make tcc-modern` currently fails closed because ARM7TDMI Thumb-1 code generation, Emerald ABI/interworking, integrated assembler coverage, ELF relocation and linker-script support, runtime support, and direct ROM image generation are incomplete.

## Clang reference build

Preserve a pre-existing modified-source Clang build by supplying its matching ROM, ELF, and map:

```sh
CLANG_BASELINE_ROM=/path/to/pokeemerald_modern.gba \
CLANG_BASELINE_ELF=/path/to/pokeemerald_modern.elf \
CLANG_BASELINE_MAP=/path/to/pokeemerald_modern.map \
make clang-baseline
```

The upstream retail `rom.sha1` does not apply to a modified source tree.

## Independent verification

GNU assembler, readelf, objdump, Capstone, Unicorn, and mGBA may be used as independent verification tools after TCC has emitted its output. They must not be dependencies of production ROM creation. Unicorn is an instruction-level oracle, not a complete GBA emulator. A finished ROM must boot and be exercised in mGBA and, ultimately, on hardware.
