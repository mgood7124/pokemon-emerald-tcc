# ROM verification and emulator validation

## Source and bootstrap policy

The complete tracked source tree for `zhyingkun/TinyCC` is vendored at `vendor/tcc`, pinned to commit `8c2bf2a85174cdc7360a9ba799821f4e617f09b4`. Its `tcc/etc/COPYING` and `tcc/etc/RELICENSING` materials and source notices are preserved. The fork's CMake files are patched to build the native compiler and shared libtcc without attempting to build a host runtime archive or demo applications. `TCC_TARGET` selects the code-generation CPU separately from the host platform, and `TCC_TARGET_OS` selects ELF/Mach-O/PE output. `TCC_TARGET=ARM` currently fails closed because this fork omitted `arm-gen.c`, `arm-link.c`, `arm-asm.c`, and `arm-tok.h`; these must be ported before an ARM-target driver can be built.

The pristine pret/pokeemerald tree is not yet present in this repository. The Makefile requires it at `pokeemerald/` and does not clone it. This keeps setup offline but means `make setup` cannot complete until the user-reviewed game source is added.

A host compiler is allowed only to bootstrap the native TCC executable:

```sh
BOOTSTRAP_CC=clang make tcc-bootstrap
```

CMake performs the native host build. The host compiler must never compile, assemble, or link Emerald production objects. The selected fork currently contains x86/i386 and x86-64 code-generation sources, not ARM7TDMI; its native bootstrap is distinct from the future GBA target backend. The existing upstream ARM code generator is not a Thumb-1 backend, so even restoring it would not satisfy Emerald's `-mthumb -mthumb-interwork -mabi=apcs-gnu -mtune=arm7tdmi -march=armv4t` build requirements.

## TCC production ROM requirements

TCC must perform preprocessing, C compilation, assembly, linking, and final GBA ROM image generation. GCC, Clang, GNU binutils, devkitARM, AGBCC, and other external toolchains are forbidden in the production path.

`make tcc-modern` currently fails closed because ARM7TDMI Thumb-1 code generation, Emerald ABI/interworking, integrated assembler coverage, ELF relocation and linker-script support, GBA runtime support, and direct ROM image generation are incomplete.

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
