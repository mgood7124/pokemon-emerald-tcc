#!/bin/sh
set -eu
ROOT=$(CDPATH= cd -- "$(dirname -- "$0")/.." && pwd)
CC=${CC:-cc}
ENCODE_OUT=$(mktemp "${TMPDIR:-/tmp}/tcc-mips-encode.XXXXXX")
RELOC_OUT=$(mktemp "${TMPDIR:-/tmp}/tcc-mips-reloc.XXXXXX")
ABI_OUT=$(mktemp "${TMPDIR:-/tmp}/tcc-mips-abi.XXXXXX")
trap 'rm -f "$ENCODE_OUT" "$RELOC_OUT" "$ABI_OUT"' EXIT HUP INT TERM
MIPS_DIR="$ROOT/vendor/tcc/libtcc/src/mips"
"$CC" -std=c99 -Wall -Wextra -Werror -I"$MIPS_DIR" \
    "$MIPS_DIR/mips-encode.c" "$ROOT/tests/tcc-mips-encode.c" \
    -o "$ENCODE_OUT"
"$ENCODE_OUT"
"$CC" -std=c99 -Wall -Wextra -Werror -I"$MIPS_DIR" \
    "$MIPS_DIR/mips-reloc.c" "$ROOT/tests/tcc-mips-reloc.c" \
    -o "$RELOC_OUT"
"$RELOC_OUT"
"$CC" -std=c99 -Wall -Wextra -Werror -I"$MIPS_DIR" \\
    "$MIPS_DIR/mips-abi.c" "$ROOT/tests/tcc-mips-abi.c" \\
    -o "$ABI_OUT"
"$ABI_OUT"
echo "MIPS Allegrex encoder, relocation, and O32 ABI tests passed ($CC)"
