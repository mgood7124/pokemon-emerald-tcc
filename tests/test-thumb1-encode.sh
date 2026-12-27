#!/bin/sh
set -eu
ROOT=$(CDPATH= cd -- "$(dirname -- "$0")/.." && pwd)
CC=${CC:-cc}
OUT="$ROOT/build/thumb1-encode-test"
mkdir -p "$ROOT/build"
"$CC" -std=c99 -Wall -Wextra -Werror \
    "$ROOT/vendor/tcc/libtcc/src/thumb1-encode.c" \
    "$ROOT/tests/test-thumb1-encode.c" -o "$OUT"
"$OUT"
echo "Thumb-1 encoding tests passed"
