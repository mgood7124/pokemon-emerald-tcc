# ROM verification and emulator validation

## Reference build: existing Clang modern ROM

The comparison baseline is the user's existing modified-source build produced
with `CC=clang make modern`. It is not the pristine pret retail ROM, so the
upstream `rom.sha1` must not be applied to it.

Preserve the existing matching ROM, ELF and map without rebuilding:

```sh
CLANG_BASELINE_ROM=/path/to/pokeemerald_modern.gba \
CLANG_BASELINE_ELF=/path/to/pokeemerald_modern.elf \
CLANG_BASELINE_MAP=/path/to/pokeemerald_modern.map \
make clang-baseline
```

The helper copies them to `build/clang-baseline/` and records SHA-256 values
in `manifest.json`. These hashes identify the exact reference artifacts.

## TCC comparison build

Build TCC from the same edited source tree that produced the Clang baseline.
Do not run the source-copy helper over that tree: it would discard edits.
Set `MODIFIED_SOURCE_DIR` to the edited checkout and run `make tcc-modern`.
The target keeps the TCC output separate from the preserved Clang artifacts.

The comparison is behavioural, not byte-for-byte. Exercise both ROMs under
the same mGBA version/configuration and compare boot, progression, graphics,
audio, save/load, and relevant project-specific changes. Record any known
nondeterministic or compiler-dependent differences. Hashes are useful for
artifact identity and regression tracking, not proof of equivalent behaviour.

TinyCC is intentionally a fast, non-optimizing compiler. Do not add an
optimizing compiler pass to its path to chase Clang's output. Keep the TCC
compile path direct and low-latency; correctness is established with
instruction, ABI, relocation, link, and emulator tests.

## Independent pristine upstream check

The original pret checksum remains a separate optional test. A pristine
checkout can be built using `make baseline-rom`; that path uses agbcc and
checks upstream's committed `rom.sha1`. It is not a prerequisite for the
modified Clang-versus-TCC comparison and must never be used to validate the
modified ROM.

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
timing. A final TCC ROM must additionally boot and be exercised in mGBA and,
ultimately, on hardware.
