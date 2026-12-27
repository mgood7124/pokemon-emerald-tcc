#!/usr/bin/env python3
"""Apply the project-owned compiler integration directly to pokeemerald/Makefile.

This is an in-place source edit, not a patch queue. The transformation is
idempotent and refuses unknown upstream layouts rather than guessing.
"""
from pathlib import Path
import sys

makefile = Path(sys.argv[1] if len(sys.argv) > 1 else "vendor/pokeemerald/Makefile")
text = makefile.read_text()
old = """  MODERNCC := $(PREFIX)gcc
  PATH_MODERNCC := PATH="$(PATH)" $(MODERNCC)
  CC1 := $(shell $(PATH_MODERNCC) --print-prog-name=cc1) -quiet
"""
new = """  # Project-owned TinyCC cc1-compatible wrapper. It reads preprocessed C
  # from stdin and emits GNU assembler text to stdout.
  TCC_GBA_CC1 ?= $(abspath ../../scripts/tcc-gba-cc1.sh)
  CC1 := sh $(TCC_GBA_CC1)
  # GCC is used only to locate the platform's existing runtime libraries;
  # it is never invoked to compile game C translation units.
  MODERNCC := $(PREFIX)gcc
  PATH_MODERNCC := PATH="$(PATH)" $(MODERNCC)
"""
if new in text:
    print(f"{makefile}: already prepared")
elif old in text:
    makefile.write_text(text.replace(old, new, 1))
    print(f"{makefile}: installed TinyCC cc1 integration")
else:
    raise SystemExit(
        f"{makefile}: expected modern compiler block not found; "
        "upstream Makefile layout changed, refusing an unsafe edit"
    )
