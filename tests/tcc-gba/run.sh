#!/bin/sh
set -eu
CC=${TCC_GBA_CC:-}
[ -n "$CC" ] || { echo "Set TCC_GBA_CC to the GBA-targeting TinyCC driver." >&2; exit 2; }
OUT=${1:-build/gba-conformance}
ROOT=$(CDPATH= cd -- "$(dirname -- "$0")/../.." && pwd)
mkdir -p "$OUT"
fail() { echo "GBA conformance: $*" >&2; exit 1; }
"$CC" -S -O2 -mthumb -mthumb-interwork -mabi=apcs-gnu -mtune=arm7tdmi -march=armv4t -mfloat-abi=soft -o "$OUT/abi.s" "$ROOT/tests/tcc-gba/abi.c" || fail "compiler rejected GBA target/ABI options"
test -s "$OUT/abi.s" || fail "compiler emitted no assembly"
AS=${AS:-arm-none-eabi-as}
command -v "$AS" >/dev/null 2>&1 || fail "missing ARM assembler"
"$AS" -mcpu=arm7tdmi --defsym MODERN=1 -o "$OUT/abi.o" "$OUT/abi.s" || fail "GNU as rejected output"
readelf -h "$OUT/abi.o" | grep -q 'Machine:.*ARM' || fail "not ARM ELF"
readelf -h "$OUT/abi.o" | grep -qi 'little endian' || fail "not little endian"
readelf -s "$OUT/abi.o" > "$OUT/symbols.txt"
grep -Fq '$t' "$OUT/symbols.txt" || fail "no Thumb mapping symbol"
readelf -r "$OUT/abi.o" > "$OUT/relocations.txt"
arm-none-eabi-objdump -dr "$OUT/abi.o" > "$OUT/disassembly.txt"
python3 "$ROOT/tests/tcc-gba/verify_assembly.py" "$OUT/abi.o" --function gba_add4 --args 1,2,3,4 --expected 10 > "$OUT/emulator-report.txt" || fail "emulator-backed assembly verification failed"
cat "$OUT/emulator-report.txt"
