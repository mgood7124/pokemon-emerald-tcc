PSPSDK source provenance and usage

Upstream PSPSDK is pinned by PSPSDK-REVISION. Its install prefix is the split
`$PSPDEV/psp/sdk` tree: headers are in `sdk/include`, PSP stub/runtime support
libraries (including `libpspuser.a` and `libcglue.a`) are in `sdk/lib`.
The PSPDEV toolchain runtime is a sibling tree at `$PSPDEV/psp/lib`, which
provides newlib `libc.a`, `libm.a`, and startup objects `crt0.o` /
`crt0_prx.o`.

Set `PSPDEV` or set `PSPSDK_ROOT` to the exact `.../psp/sdk` directory.
`make psp-sdk-check` validates both halves and `make psp-sdk-flags` prints
the resolved include, library and startup paths. Set `PSP_OUTPUT_KIND=prx`
to select the PRX startup object; the default is ELF.

The SDK's GCC/binutils must not compile, assemble or link application code.
TCC must own those operations. GNU/LLVM tools remain independent verification
oracles only. This configuration currently consumes an installed SDK; the
full PSPSDK source tree and library build are not yet vendored into this repo.

## TCC-side PSP ELF bootstrap writer

The adjacent TinyCC MIPS backend foundation now includes
`vendor/tcc/libtcc/src/mips/mips-psp-elf.c`, a small ELF32 little-endian
`ET_EXEC` writer. It supports both a minimal one-segment RX layout and a two-segment image
layout: RX text followed by RW data plus zero-fill BSS. Each load segment is
4 KiB aligned and file/virtual-address congruent. BSS increases the data
segment's memory size without increasing its file size. The standalone test
emits the two-segment fixture and runs
`scripts/verify-psp-artifact.py` against the result.

This is still a layout writer, not a complete executable linker: it does not
resolve symbols or relocations into a final image, synthesize startup code,
integrate with TinyCC's `tcc -o` path, or produce a loadable PSP PRX module.
The separate ELF32 `ET_REL` writer and MIPS instruction/ABI primitives remain
isolated foundations, not a complete Allegrex compiler backend.
