# Pokémon Emerald with TinyCC

This workspace develops a **self-contained TinyCC toolchain** for building a
modified Pokémon Emerald ROM. The long-term production requirement is strict:
TCC must preprocess, compile, assemble, link, and emit the final GBA ROM itself.
The production build must not invoke GCC, Clang, GNU `as`, `ld`,
`ar`, `objcopy`, devkitARM, AGBCC, or another external
compiler/toolchain.

## Source trees

Run:

```sh
make setup
```

- `vendor/pokeemerald`: pristine, shallow-cloned upstream checkout.
- `vendor/tcc`: TinyCC source.
- `work/pokeemerald-tcc`: disposable copy for future Emerald-specific
  integration and game-side modifications.

The original upstream checkout is not patched by this project.

## Bootstrap and self-hosting

An existing host compiler is permitted **only to bootstrap the first native
TCC executable**. Select it explicitly:

```sh
make tcc-source
BOOTSTRAP_CC=clang make tcc-bootstrap
make tcc-selfhost
```

Use `BOOTSTRAP_CC=gcc` or another suitable host compiler if Clang is not
available. The bootstrap executable is installed at
`build/tcc-bootstrap/bin/tcc`.

The self-host stage copies the TinyCC source to a clean build directory,
configures it with the bootstrap TCC as `CC`, builds and installs a second
TCC at `build/tcc-selfhost/bin/tcc`, then uses that compiler to build and run
a native probe executable. This establishes that TCC can compile itself; it
does **not** establish that its ARM/GBA backend is complete.

After the bootstrap exists, the self-host build must use TCC as its compiler.
The host still needs ordinary operating-system build utilities (shell, make,
Python where project scripts require it, and system headers/libraries), but
must not need another compiler to rebuild TCC.

## Emerald production build status

`make tcc-modern` is intentionally gated and currently exits with a clear
unsupported-status message. It does not delegate to pokeemerald's
`make modern`, because that build system can invoke an external assembler,
linker, archive tool, or runtime-library lookup. It does not silently fall
back to GCC or Clang.

The current TinyCC ARM backend is not yet a complete GBA backend. Blocking
work includes:

1. ARMv4T ARM7TDMI Thumb-1 code generation.
2. Emerald-compatible APCS/GNU soft-float calling convention and interworking.
3. A complete integrated ARM/Thumb assembler for the project's assembly.
4. Required ELF relocations, symbol handling, archives, section placement,
   and linker-script semantics implemented inside TCC.
5. Runtime support and direct final GBA ROM image generation.
6. End-to-end build and boot validation.

The intended production command will take the Emerald source/build manifest
and produce the ELF and GBA ROM through TCC's own driver and integrated
toolchain. Until those capabilities exist, this repository does not claim to
produce a TCC-built Emerald ROM.

TinyCC must remain a **fast, non-optimizing compiler**. Do not add expensive
optimization passes to imitate Clang/GCC. Prioritize compile latency, correct
code generation, ABI conformance, and runtime correctness.

## Clang reference artifacts

An existing modified-source Clang build can be preserved for later behavioural
comparison. Supply all three matching artifacts:

```sh
CLANG_BASELINE_ROM=/path/to/pokeemerald_modern.gba \
CLANG_BASELINE_ELF=/path/to/pokeemerald_modern.elf \
CLANG_BASELINE_MAP=/path/to/pokeemerald_modern.map \
make clang-baseline
```

This records immutable copies and SHA-256 hashes under
`build/clang-baseline/`. The upstream `rom.sha1` does not apply to a modified
source tree. The Clang baseline is for later comparison only; it is not a
production dependency or a byte-for-byte target.

## Independent verification

Independent inspection tools and emulators may verify TCC output, but must
never participate in producing the production ROM. The dependency-audit
helper checks a captured build log for common external toolchain commands:

```sh
sh scripts/check-tcc-production-deps.sh build/tcc-emerald-build.log
```

This is a guardrail, not a complete proof: final CI should also record actual
process execution (for example with an OS process tracer) and reject any
external compiler, assembler, linker, archive, or object-copy invocation.

Unicorn can execute selected ARM/Thumb instructions but is not a complete GBA
emulator. A finished ROM must additionally boot and be exercised in mGBA and,
ultimately, on hardware.

## Optional pristine upstream checksum

The original pret checksum test is separate from the modified TCC project.
It uses the legacy AGBCC toolchain and is not a prerequisite for TCC
development or validation. It must never be used to validate a modified ROM.

## Licensing

pokeemerald and TinyCC retain their respective upstream licenses. See their
source checkouts for license and asset-distribution details.
