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

## Current status

The host TinyCC build and the pokeemerald source checkout are bootstrapped.
A ROM build is **not yet claimed to work**.

The upstream pokeemerald `make modern` target expects an ARM7TDMI / ARMv4T
Thumb compiler and a GCC-compatible `cc1`-to-assembler pipeline. The current
upstream TinyCC ARM backend emits ARM-state code and does not provide the
required Thumb code-generation interface. The integration must implement and
test that backend and adapt the compiler invocation before it can produce a
valid modern ROM.

The `make modern` wrapper deliberately fails with a clear diagnostic until
those requirements are met; it will not silently substitute GCC.

## Build host TinyCC

```sh
make setup
make tcc
```

## Build the modern ROM

Once the TinyCC Thumb backend and integration are implemented:

```sh
make modern
```

The expected output from the upstream modern target is
`vendor/pokeemerald/pokeemerald_modern.gba`.

## Licensing

pokeemerald and TinyCC retain their respective upstream licenses. See their
source checkouts for license and asset-distribution details.
