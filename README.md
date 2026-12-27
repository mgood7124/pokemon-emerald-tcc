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

The source preparers modify the TinyCC checkout and a separate Emerald copy
in place; both transformations are idempotent. Run `make prepare-pokeemerald`
to create and prepare `work/pokeemerald-tcc`, or `make tcc` to apply the
TinyCC source-side safety change and build the native compiler. `make test`
runs the source-preparer and copy-isolation tests.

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

## Baseline and emulator verification

The pristine source remains in `vendor/pokeemerald`; `work/pokeemerald-tcc`
is recreated as a separate copy for TinyCC changes. `make verify-rom` first
builds the untouched GCC baseline, records its SHA-256 and source commit in
`build/baseline-rom.json`, then builds the modified copy with TinyCC and
requires a byte-identical ROM hash. The hash is derived from the actual
baseline build rather than guessed in advance.

Build the full-system emulator from source with `make mgba`, then launch a ROM
with `make run-mgba ROM=work/pokeemerald-tcc/pokeemerald_modern.gba`.

The assembly test uses Capstone for ARMv4T Thumb-1 instruction verification
and Unicorn to execute compiled functions and check their results. Install
with `python3 -m pip install capstone unicorn`. Unicorn is an instruction-level
emulator; full ROM boot validation still requires a GBA emulator such as
[mGBA](https://github.com/mgba-emu/mgba). See
[`docs/ROM-AND-EMULATOR-VALIDATION.md`](docs/ROM-AND-EMULATOR-VALIDATION.md).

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
GCC for game C compilation. `make modern` first builds and hashes the untouched GCC baseline, then prepares
the isolated TinyCC copy. It stops with a clear diagnostic if the dedicated GBA
compiler is absent; it will not silently substitute GCC.

## Build the modern ROM

Once the missing backend and integration are implemented:

```sh
make modern
```

The pristine reference ROM is `vendor/pokeemerald/pokeemerald_modern.gba`;
the TinyCC candidate is `work/pokeemerald-tcc/pokeemerald_modern.gba`.

## Licensing

pokeemerald and TinyCC retain their respective upstream licenses. See their
source checkouts for license and asset-distribution details.