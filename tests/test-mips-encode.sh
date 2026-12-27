#!/bin/sh
set -eu
ROOT=$(CDPATH= cd -- "$(dirname -- "$0")/.." && pwd)
CC=${CC:-cc}
OUT=$(mktemp "${TMPDIR:-/tmp}/tcc-mips-encode.XXXXXX")
trap 'rm -f "$OUT"' EXIT HUP INT TERM
"$CC" -std=c99 -Wall -Wextra -Werror -I"$ROOT/vendor/tcc/libtcc/src/mips" \
    "$ROOT/vendor/tcc/libtcc/src/mips/mips-encode.c" \
    "$ROOT/tests/tcc-mips-encode.c" -o "$OUT"
"$OUT"
echo "MIPS Allegrex encoder primitive tests passed ($CC)"
