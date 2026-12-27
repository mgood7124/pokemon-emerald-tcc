#!/usr/bin/env python3
"""Apply project-owned safety changes directly to the TinyCC source tree."""
from pathlib import Path
import sys

source = Path(sys.argv[1] if len(sys.argv) > 1 else "vendor/tcc/libtcc.c")
text = source.read_text()
marker = 'return tcc_error_noabort("GBA target: Thumb code generation is not implemented");'
if marker in text:
    print(f"{source}: already prepared")
else:
    anchor = """        case TCC_OPTION_m:
            if (set_flag(s, options_m, optarg) < 0) {
"""
    replacement = """        case TCC_OPTION_m:
#ifdef TCC_TARGET_ARM
            /* Never accept Thumb mode until the backend emits real Thumb-1. */
            if (!strcmp(optarg, "thumb") ||
                !strcmp(optarg, "thumb-interwork"))
                return tcc_error_noabort("GBA target: Thumb code generation is not implemented");
#endif
            if (set_flag(s, options_m, optarg) < 0) {
"""
    if anchor not in text:
        raise SystemExit(
            f"{source}: expected ARM option parser not found; "
            "refusing an unsafe source edit"
        )
    source.write_text(text.replace(anchor, replacement, 1))
    print(f"{source}: installed explicit Thumb-mode rejection")
