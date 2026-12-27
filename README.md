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

## Current status

A valid modern ROM build is **not yet implemented**.

The upstream pokeemerald `make modern` target expects an ARM7TDMI / ARMv4T
Thumb compiler and a GCC-compatible `cc1`-to-assembler pipeline. TinyCC's
existing ARM cross target emits ARM-state code. It also selects an FPA or VFP
floating-point ABI variant, neither of which is the soft-float APCS/GNU
configuration required by this GBA build.

The remaining work is to implement ARMv4T Thumb code generation, the correct
APCS/GNU soft-float ABI, and the compiler-driver integration, then validate
them with assembly/link and ROM smoke tests. The `make modern` wrapper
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