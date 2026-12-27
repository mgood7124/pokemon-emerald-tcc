# Pokémon Emerald with TinyCC

This workspace builds upstream [pret/pokeemerald](https://github.com/pret/pokeemerald)
and develops a separate modified Emerald tree for TinyCC.

## Source trees

Run:

```sh
make setup
```

- `vendor/pokeemerald`: pristine, shallow-cloned upstream checkout.
- `vendor/tcc`: shallow-cloned TinyCC source.
- `work/pokeemerald-tcc`: disposable copy where Emerald's modern build
  integration and game-side modifications are made.

The original checkout is never patched by this project. The copy is recreated
from the pristine checkout before the modified build.

## Verification and build paths

There are deliberately two different build paths:

1. **Original verification:** `make verify-rom` first builds pret/agbcc from
   source using the Termux helper, installs it into the pristine
   `vendor/pokeemerald` checkout, then runs upstream's original non-modern
   `make compare` target. That builds `pokeemerald.gba` with agbcc and checks
   it against upstream's committed `rom.sha1`
   (`f3ae088181bf583e55daf962a92bb46f4f1d07b7`).
2. **Modified Emerald:** after the original checksum passes, the project
   recreates `work/pokeemerald-tcc`, applies the modern Makefile integration,
   and runs `make modern` there using `TCC_GBA_BIN`.

These ROMs are different build configurations. We do **not** compare the
modern ROM against the original agbcc SHA-1; upstream's SHA-1 validates the
original path only. The modified modern build must pass its compiler,
assembly, link, and emulator checks independently.

Useful commands:

```sh
make agbcc              # build/install pret/agbcc into pristine checkout
make baseline-rom       # upstream original build + official SHA-1 check
make prepare-pokeemerald
make verify-rom         # original verification, then modified modern build
make test
```

The dedicated GBA TinyCC compiler defaults to
`build/tcc-gba/bin/tcc`; override it with `TCC_GBA_BIN=/path/to/tcc-gba`.

## Termux

The intended build host is Termux on Android. Install the basic host tools:

```sh
pkg update
pkg install git make python clang binutils coreutils
```

The project scripts use POSIX shell, Python 3, Make, Git and standard checksum
utilities. The original verification now has a dedicated
`scripts/build-agbcc-termux.sh` helper. It clones the official pret/agbcc
source, fixes its POSIX-shell redirection and hard-coded i386 host setting,
builds its legacy GCC components, and installs the resulting tools into the
pristine checkout. It requires `clang`, `clang++`, and ARM bare-metal
assembler/archive tools (`arm-none-eabi-as` and `arm-none-eabi-ar`). The
legacy GCC bootstrap is serial in upstream's build script and can take a
while; this is not a quick compiler build.

The old configure scripts may still reject a modern Android host triplet.
Override `AGBCC_BUILD_HOST` if the configure host needs adjustment. If the
native Termux bootstrap fails on an unsupported host/configuration, use a
Debian/Ubuntu environment under `proot-distro` as the compatibility fallback;
the helper does not silently substitute another compiler. The modified modern
path separately needs an ARM bare-metal GNU toolchain (assembler, linker,
objcopy and related runtime libraries) and the in-development GBA TinyCC
backend. Install the ARM toolchain packages
available for your Termux repository, or build/provide that toolchain
separately and put its binaries on `PATH`. Check availability with:

```sh
command -v arm-none-eabi-as arm-none-eabi-ar arm-none-eabi-ld arm-none-eabi-objcopy
```

If you have devkitARM installed outside `PATH`, set `DEVKITARM` before
building; the helper prepends its `bin` directory automatically:

```sh
export DEVKITARM=/path/to/devkitARM
make agbcc
```

Some upstream host utilities or emulator frontends may need Termux-specific
dependency adjustments; a desktop mGBA SDL/Qt frontend is not required for the
core compiler/ROM build. Do not assume that a successful host TinyCC build
means its ARMv4T Thumb backend is complete.

## TinyCC status and conformance

TinyCC's existing ARM cross backend emits ARM-state code, not the ARMv4T
Thumb-1 required by Emerald's modern build. The required APCS/GNU soft-float
ABI, ELF relocation behavior, and runtime integration are also incomplete.
The project explicitly rejects Thumb options until real Thumb code generation
exists; it will not silently fall back to GCC for game C compilation.

The `tests/tcc-gba` harness is intended to assemble, audit and execute
compiler-generated code using Capstone and Unicorn:

```sh
python3 -m pip install capstone unicorn
TCC_GBA_CC=/path/to/candidate-tcc make tcc-gba-check
```

Unicorn is an instruction-level emulator, not a complete GBA emulator. Once a
valid modern ROM exists, boot and gameplay validation should additionally be
performed in mGBA and on hardware.

## Current status

A working GBA TinyCC backend and successful modified modern ROM build have
**not** yet been delivered or tested. The source/build workflow is in place;
ARMv4T Thumb-1 code generation, the soft-float calling convention, ELF and
relocation correctness, runtime support, and end-to-end validation remain
blocking work.

## Licensing

pokeemerald and TinyCC retain their respective upstream licenses. See their
source checkouts for license and asset-distribution details.
