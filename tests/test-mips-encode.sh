#!/bin/sh
set -eu
ROOT=$(CDPATH= cd -- "$(dirname -- "$0")/.." && pwd)
CC=${CC:-cc}
ENCODE_OUT=$(mktemp "${TMPDIR:-/tmp}/tcc-mips-encode.XXXXXX")
RELOC_OUT=$(mktemp "${TMPDIR:-/tmp}/tcc-mips-reloc.XXXXXX")
trap 'rm -f "$ENCODE_OUT" "$RELOC_OUT"' EXIT HUP INT TERM
MIPS_DIR="$ROOT/vendor/tcc/libtcc/src/mips"
"$CC" -std=c99 -Wall -Wextra -Werror -I"$MIPS_DIR" \
    "$MIPS_DIR/mips-encode.c" "$ROOT/tests/tcc-mips-encode.c" \
    -o "$ENCODE_OUT"
"$ENCODE_OUT"
"$CC" -std=c99 -Wall -Wextra -Werror -I"$MIPS_DIR" \
    "$MIPS_DIR/mips-reloc.c" "$ROOT/tests/tcc-mips-reloc.c" \
    -o "$RELOC_OUT"
"$RELOC_OUT"
echo "MIPS Allegrex encoder and relocation tests passed ($CC)"
