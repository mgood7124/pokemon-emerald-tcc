# ROM reproducibility and emulator validation

## Separate source trees

- `vendor/pokeemerald` is the pristine, shallow-cloned pret checkout. It is
  never passed to either source preparer.
- `work/pokeemerald-tcc` is recreated from that pristine checkout for every
  modified build. All TinyCC-specific Makefile changes and generated files live
  there.
- The copy script refuses a dirty tracked baseline and excludes its Git
  metadata, so changes to the working copy cannot alter the upstream checkout.

## Baseline hash procedure

`make verify-rom` (also run by `make modern`) performs this sequence:

1. Build `make modern` in the unmodified baseline with the upstream GCC
   toolchain.
2. Record the baseline ROM SHA-256, upstream commit, and ROM filename in
   `build/baseline-rom.json`.
3. Recreate the separate modified working tree from the baseline.
4. Apply the TinyCC integration only to the copy and build it with the
   dedicated GBA TinyCC.
5. Compare the TinyCC ROM SHA-256 with the recorded baseline hash. Any
   mismatch is a hard failure.

The baseline manifest is a build artifact, not a hard-coded guessed digest:
it is derived from the exact pristine source commit and toolchain used for
that run. For a release/CI golden, archive the manifest and ROM together and
pin the GCC/binutils versions. Byte identity is intentionally strict; if a
different compiler produces different code, the hash gate will fail and the
difference must be explained and separately validated rather than silently
accepted.

## Assembly verification

`tests/tcc-gba/run.sh` compiles the ABI probes to assembly, assembles them
with GNU `as` for ARM7TDMI, checks ELF and Thumb mapping symbols, and then
runs `verify_assembly.py`.

The verifier uses Capstone to decode the selected function and applies an
ARMv4T Thumb-1 instruction allowlist. It then executes the compiled function
in Unicorn's ARM Thumb emulator with controlled registers and stack, checking
the returned result. This makes the emulator an execution oracle for generated
machine code, not merely a disassembler. Add more ABI cases and expected
register/memory outcomes as backend features are implemented.

Install its Python dependencies with:

```sh
python3 -m pip install capstone unicorn
```

Unicorn is an instruction-level CPU emulator; it does not model the full GBA
memory map, peripherals, BIOS, or timing. A final ROM must additionally boot
and be exercised in a full GBA emulator such as mGBA (built from its source
repository) and, ultimately, on hardware. A successful Unicorn probe is not
proof of a working ROM.
