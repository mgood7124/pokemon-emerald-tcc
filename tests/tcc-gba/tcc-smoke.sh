#!/bin/sh
# Prove TCC itself emits an ARM ELF relocatable object without GNU as.
set -eu
ROOT=$(CDPATH= cd -- "$(dirname -- "$0")/../.." && pwd)
CC=${TCC_GBA_CC:-"$ROOT/build/tcc-arm/bin/tcc"}
OUT=${1:-"$ROOT/build/tcc-gba-smoke"}
command -v "$CC" >/dev/null 2>&1 || { echo "Missing TCC compiler: $CC" >&2; exit 2; }
mkdir -p "$OUT"
"$CC" -std=gnu89 -O0 -c "$ROOT/tests/tcc-gba/smoke.c" -o "$OUT/smoke.o"
test -s "$OUT/smoke.o"
readelf -h "$OUT/smoke.o" | grep -q 'Machine:.*ARM'
readelf -h "$OUT/smoke.o" | grep -qi 'little endian'
readelf -s "$OUT/smoke.o" | grep -q 'emerald_smoke_add'
echo "TCC integrated ARM ELF smoke test passed: $OUT/smoke.o"
