# ARM backend source provenance

The initial ARM backend files in this directory are imported from the official TinyCC development mirror:

- Repository: https://github.com/TinyCC/tinycc
- Branch: mob
- Commit: 99bb05f00fa6494edb695c2e4df8140ef85e9c0a
- Upstream version at that commit: 0.9.28rc
- Files: arm-gen.c, arm-link.c, arm-asm.c, arm-tok.h

The compiler core remains the pinned zhyingkun/TinyCC 0.9.27 snapshot. These newer backend files are a compatibility port and must be reviewed/tested against that core; their presence is not evidence of full ARM7TDMI or Thumb-1 support. Preserve each file's copyright and licence headers.
