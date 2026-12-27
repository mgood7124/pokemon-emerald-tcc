#!/bin/sh
set -eu
ROOT=$(CDPATH= cd -- "$(dirname -- "$0")/.." && pwd)
CC=${CC:-cc}
TMP=$(mktemp -d "${TMPDIR:-/tmp}/tcc-psp-link.XXXXXX")
trap 'rm -rf "$TMP"' EXIT HUP INT TERM
MIPS_DIR="$ROOT/vendor/tcc/libtcc/src/mips"
"$CC" -std=c99 -Wall -Wextra -Werror -I"$MIPS_DIR" \
    "$MIPS_DIR/mips-reloc.c" "$MIPS_DIR/mips-psp-elf.c" \
    "$MIPS_DIR/mips-psp-link.c" "$ROOT/tests/tcc-mips-psp-link.c" \
    -o "$TMP/test-psp-link"
"$TMP/test-psp-link" "$TMP/linked.elf"
python3 "$ROOT/scripts/verify-psp-artifact.py" "$TMP/linked.elf" --kind elf
echo "PSP MIPS text linker and independent ELF verifier passed ($CC)"
