# ROM verification and emulator validation

## TCC bootstrap and self-host test

An existing host compiler is permitted only for the initial native TCC
bootstrap. Run `BOOTSTRAP_CC=clang make tcc-bootstrap`, then
`make tcc-selfhost`. The second stage uses the bootstrap TCC as its compiler
to build a clean copy of TinyCC and runs a native executable produced by the
self-hosted compiler. This verifies host self-hosting only; it does not imply
that the GBA backend or Emerald build is complete.

## TCC production ROM requirements

The production ROM path must use TCC for preprocessing, C compilation,
assembly, linking, and final ROM image generation. GCC, Clang, GNU binutils,
devkitARM, AGBCC, or any other external compiler/toolchain may not be invoked
by that path. External inspection and emulation are permitted only after TCC
has produced its artifacts.

`make tcc-modern` currently fails closed because Thumb-1 code generation,
the Emerald ABI, integrated assembly coverage, linker-script/relocation
support, runtime support, and direct GBA image generation are not complete.
It must not fall back to the existing pokeemerald `make modern` path.

## Clang reference build

A pre-existing modified-source Clang build can be preserved for later
behavioural comparison. Supply its matching ROM, ELF, and map:

```sh
CLANG_BASELINE_ROM=/path/to/pokeemerald_modern.gba \
CLANG_BASELINE_ELF=/path/to/pokeemerald_modern.elf \
CLANG_BASELINE_MAP=/path/to/pokeemerald_modern.map \
make clang-baseline
```

The helper stores copies and SHA-256 hashes in
`build/clang-baseline/`. This baseline is not a production dependency and
the upstream retail `rom.sha1` must not be applied to modified source.

When a TCC ROM becomes available, compare boot, gameplay, progression,
graphics, audio, save/load, and project-specific behaviour under the same
mGBA version/configuration. Hashes identify artifacts; they are not a
behavioural equivalence test. TinyCC remains intentionally fast and
non-optimizing.

## Independent assembly verification

The GBA conformance harness can use GNU assembler, readelf, objdump, Capstone,
and Unicorn as independent verification tools. Those tools are test oracles
only and must not be used by the production ROM build. The current harness
uses `-O0` to avoid turning the compiler into an optimization project.
Unicorn executes selected instructions; it is not a complete GBA emulator.

Install optional Python test dependencies with:

```sh
python3 -m pip install capstone unicorn
```

A finished ROM must additionally boot and be exercised in mGBA and,
ultimately, on hardware.

## Optional pristine upstream checksum

The original pret checksum is a separate optional check for an unmodified
upstream checkout built with the legacy AGBCC path. It does not validate the
modified TCC ROM and is not part of the TCC bootstrap or production path.
