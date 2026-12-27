# ROM verification and emulator validation

## Source and bootstrap policy

The complete tracked source tree for `zhyingkun/TinyCC` is vendored at `vendor/tcc`, pinned to commit `8c2bf2a85174cdc7360a9ba799821f4e617f09b4`. Its `tcc/etc/COPYING` and `tcc/etc/RELICENSING` materials and source notices are preserved. The fork's CMake files are patched to build the native compiler and shared libtcc without attempting to build a host runtime archive or demo applications. `TCC_TARGET` selects the code-generation CPU separately from the host platform, and `TCC_TARGET_OS` selects ELF/Mach-O/PE output. The fork originally omitted `arm-gen.c`, `arm-link.c`, `arm-asm.c`, and `arm-tok.h`. The ARM generator and linker are imported from the official TinyCC 0.9.27 final update; the integrated ARM assembler and token table are imported from official TinyCC 0.9.28rc. The compatibility port now builds successfully in CI and passes ARM C compilation, integrated ARM assembly, and static ARM ELF linking smoke tests.

The pristine pret/pokeemerald tree is not yet present in this repository. The Makefile requires it at `pokeemerald/` and does not clone it. This keeps setup offline but means `make setup` cannot complete until the user-reviewed game source is added.

A host compiler is allowed only to bootstrap the native TCC executable:

```sh
BOOTSTRAP_CC=clang make tcc-bootstrap
```

CMake performs the native host build. The host compiler must never compile, assemble, or link Emerald production objects. The native bootstrap is distinct from the GBA target backend. The imported ARM code generator emits ARM-state code and is not a Thumb-1 backend, so the passing ARM-state tests do not satisfy Emerald's `-mthumb -mthumb-interwork -mabi=apcs-gnu -mtune=arm7tdmi -march=armv4t` build requirements.

## TCC production ROM requirements

TCC must perform preprocessing, C compilation, assembly, linking, and final GBA ROM image generation. GCC, Clang, GNU binutils, devkitARM, AGBCC, and other external toolchains are forbidden in the production path.

`make tcc-modern` now builds the ARM-state target driver first, then fails closed because ARM7TDMI Thumb-1 code generation, Emerald ABI/interworking, full integrated assembler coverage for Thumb-1, GBA-specific ELF relocation and linker-script/memory layout, GBA runtime support, and direct ROM image generation are incomplete. The native ARM-state linker smoke test is not a substitute for a GBA ROM link.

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
