# ROM verification and emulator validation

## Source isolation

- `vendor/pokeemerald` is the pristine shallow-cloned pret checkout.
- `work/pokeemerald-tcc` is recreated from that checkout for modifications.
- The copy helper refuses tracked changes in the baseline and excludes its
  Git metadata. Preparers run only against the working copy.

## Two distinct build paths

### 1. Original upstream checksum verification

The committed `rom.sha1` describes the original `pokeemerald.gba` ROM,
not the modern build. Run `make agbcc` to build pret/agbcc from source and install it into the
pristine checkout, then run `make compare`. The Termux helper corrects the
upstream build script's non-POSIX redirection and i386-only host triplet before
building. The legacy GCC bootstrap is serial and may take a while. Upstream's
Makefile builds the non-modern agbcc target and checks the resulting ROM with
`rom.sha1`. The verification script also invokes the checksum utility
directly and records the upstream commit and verified digest in
`build/upstream-rom.json`.

This is the canonical test that the original source and original build path
produce the expected retail ROM.

### 2. Modified Emerald modern build

After the original checksum passes, the script recreates
`work/pokeemerald-tcc`, applies the project-owned Makefile integration, and
runs `make modern` there with the dedicated GBA TinyCC executable.

The modern ROM is not expected to match `rom.sha1`: it is produced through a
different compiler/build configuration. Do not compare its hash to the
original agbcc ROM. Validate it independently with compiler conformance
tests, ELF/Thumb instruction checks, link checks, and full-system GBA
emulation.

## Termux build host

The project targets Termux as its Android build environment. Keep scripts
POSIX-shell compatible and avoid assumptions about GNU/Linux distribution
paths. Host prerequisites include Git, Make, Python 3, Clang/Clang++, and standard
core utilities. Building agbcc also requires ARM bare-metal assembler/archive
tools. Its old configure scripts may not recognise every Android host triplet;
`AGBCC_BUILD_HOST` is configurable. If the native Termux bootstrap fails, a
Debian/Ubuntu userspace under `proot-distro` is the compatibility fallback.
The modern GBA build separately needs ARM bare-metal binutils/toolchain
components and libraries compatible with the expected ARM7TDMI ABI. Availability and packaging of those cross tools varies by
Termux repository/device, so verify the actual `arm-none-eabi-*` commands
before attempting the modern build.

## Assembly verification

The `tests/tcc-gba` runner is designed to compile candidate ABI probes,
assemble them for ARM7TDMI, inspect ELF/Thumb metadata, disassemble with
Capstone, and execute selected functions in Unicorn's Thumb CPU emulator.
It is a machine-code-level test, not a full GBA hardware simulation.

Install Python dependencies with:

```sh
python3 -m pip install capstone unicorn
```

Unicorn does not model the complete GBA memory map, peripherals, BIOS or
timing. A final modern ROM must additionally boot and be exercised in a
full-system GBA emulator such as mGBA and, ultimately, on hardware.
