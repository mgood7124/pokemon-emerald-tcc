# Pokémon Emerald with TinyCC

This repository is an integration workspace for building the upstream
[pret/pokeemerald](https://github.com/pret/pokeemerald) project with a
source-built, modified TinyCC compiler.

## Source checkouts

The setup uses shallow clones to avoid downloading full upstream history:

```sh
make setup
```

This checks out:

- `vendor/pokeemerald` from `pret/pokeemerald` (default branch, depth 1)
- `vendor/tcc` from `TinyCC/tinycc` (default branch, depth 1)

## Build TinyCC

```sh
make setup
make tcc
```

This builds the host compiler from TinyCC source. To build and smoke-test the
existing ARM cross backend:

```sh
make tcc-arm
```

The ARM smoke test verifies that TinyCC emits an ARM ELF object. It exercises
the existing ARM-state backend only; it is not evidence of Thumb support.

The source preparers modify the checked-out upstream files directly and are
idempotent. Run `make prepare-pokeemerald` to install the game's TinyCC `cc1`
wrapper integration, or `make tcc` to apply the TinyCC source-side safety
change and build the native compiler. `make test` runs the preparer unit tests.

## GBA compiler conformance probes

A first compiler ABI probe suite lives in `tests/tcc-gba`. It exercises integer
argument passing, 64-bit values, aggregate arguments/returns, software
floating-point operations, and volatile memory access. Run it against a
candidate compiler with:

```sh
TCC_GBA_CC=/path/to/tcc-gba make tcc-gba-check
```

The runner checks ARM ELF output and records disassembly, symbols, and
relocations. Passing this initial probe set is necessary but not sufficient:
full instruction-set auditing, GCC reference comparisons, mixed-state
interworking, and ROM/emulator tests remain required. See `DESIGN.md` for the
rewrite architecture and acceptance gates.

## Current status

A valid modern ROM build is **not yet implemented**.

The upstream pokeemerald `make modern` target expects an ARM7TDMI / ARMv4T
Thumb compiler and a GCC-compatible `cc1`-to-assembler pipeline. TinyCC's
existing ARM cross target emits ARM-state code. It also selects an FPA or VFP
floating-point ABI variant, neither of which is the soft-float APCS/GNU
configuration required by this GBA build.

The project now has an in-place Emerald Makefile preparer and a TinyCC wrapper
for the real `cc1`-style pipeline (preprocessed C on stdin, GNU assembly on
stdout). The remaining work is the compiler itself: ARMv4T Thumb-1 code
generation, the APCS/GNU soft-float calling convention, ELF/relocation
correctness, and a compatible runtime. `make modern` looks for a dedicated
`build/tcc-gba/bin/tcc`; it will not substitute the native host compiler or
GCC for game C compilation. The `make modern` wrapper
deliberately fails with a diagnostic until that work is complete; it will not
silently substitute GCC.

## Build the modern ROM

Once the missing backend and integration are implemented:

```sh
make modern
```

The expected output from the upstream modern target is
`vendor/pokeemerald/pokeemerald_modern.gba`.

## Licensing

pokeemerald and TinyCC retain their respective upstream licenses. See their
source checkouts for license and asset-distribution details.