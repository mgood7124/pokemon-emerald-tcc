# ARM backend source provenance

The compiler core is pinned to zhyingkun/TinyCC 0.9.27 (see ../UPSTREAM-REVISION).

- ARM code generator and ELF relocation linker: official TinyCC 0.9.27 final update, commit d348a9a51d32cece842b7885d27a411436d7887b, repository https://github.com/TinyCC/tinycc.
- ARM integrated assembler and ARM instruction token table: official TinyCC development mirror 0.9.28rc, commit 99bb05f00fa6494edb695c2e4df8140ef85e9c0a, repository https://github.com/TinyCC/tinycc.

The 0.9.28rc assembler is being adapted to the 0.9.27 core. The ARM code generator emits ARM-state instructions; it does not implement Thumb-1 code generation. Preserve source-level copyright and licence notices.
