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
