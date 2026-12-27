#!/bin/sh
set -eu
ROOT=$(CDPATH= cd -- "$(dirname -- "$0")/.." && pwd)
CC=${CC:-cc}
TMP=$(mktemp -d "${TMPDIR:-/tmp}/tcc-psp-elf.XXXXXX")
trap 'rm -rf "$TMP"' EXIT HUP INT TERM
MIPS_DIR="$ROOT/vendor/tcc/libtcc/src/mips"
"$CC" -std=c99 -Wall -Wextra -Werror -I"$MIPS_DIR" \
    "$MIPS_DIR/mips-psp-elf.c" "$ROOT/tests/tcc-mips-psp-elf.c" \
    -o "$TMP/test-psp-elf"
"$TMP/test-psp-elf" "$TMP/minimal-psp.elf"
python3 "$ROOT/scripts/verify-psp-artifact.py" "$TMP/minimal-psp.elf" --kind elf
echo "PSP ELF32 executable writer and independent verifier passed ($CC)"
