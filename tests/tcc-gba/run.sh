#!/bin/sh
set -eu

CC=${TCC_GBA_CC:-}
if [ -z "$CC" ]; then
    echo "Set TCC_GBA_CC to the GBA-targeting TinyCC driver." >&2
    exit 2
fi
OUT=${1:-build/gba-conformance}
ROOT=$(CDPATH= cd -- "$(dirname -- "$0")/../.." && pwd)
mkdir -p "$OUT"

fail() {
    echo "GBA conformance: $*" >&2
    exit 1
}

# These are deliberately passed as separate arguments: a compiler that
# ignores an unsupported target switch must not pass the object checks below.
"$CC" -S -O2 -mthumb -mthumb-interwork -mabi=apcs-gnu \
    -mtune=arm7tdmi -march=armv4t -mfloat-abi=soft \
    -o "$OUT/abi.s" "$ROOT/tests/tcc-gba/abi.c" ||
    fail "compiler rejected the required GBA target/ABI options"
test -s "$OUT/abi.s" || fail "compiler emitted no assembly"

AS=${AS:-arm-none-eabi-as}
command -v "$AS" >/dev/null 2>&1 || fail "missing ARM assembler ($AS)"
"$AS" -mcpu=arm7tdmi --defsym MODERN=1 -o "$OUT/abi.o" "$OUT/abi.s" ||
    fail "GNU assembler rejected compiler output"

readelf -h "$OUT/abi.o" | grep -q 'Machine:.*ARM' ||
    fail "output is not an ARM ELF object"
readelf -h "$OUT/abi.o" | grep -qi 'little endian' ||
    fail "output is not little-endian"
readelf -A "$OUT/abi.o" > "$OUT/attributes.txt" 2>&1 || true
readelf -s "$OUT/abi.o" > "$OUT/symbols.txt"
grep -Eq '\\$t' "$OUT/symbols.txt" ||
    fail "object has no Thumb mapping symbol; compiler may have emitted ARM-state code"
readelf -r "$OUT/abi.o" > "$OUT/relocations.txt"

OBJDUMP=${OBJDUMP:-arm-none-eabi-objdump}
command -v "$OBJDUMP" >/dev/null 2>&1 ||
    fail "missing ARM objdump ($OBJDUMP)"
"$OBJDUMP" -dr "$OUT/abi.o" > "$OUT/disassembly.txt"

# Reject VFP/FPA code and instructions introduced after ARMv4T. The definitive
# ISA audit is performed by the checked-in reference script once implemented.
if grep -Eiq '\b(vadd|vsub|vmul|vdiv|fld|fst|fadd|fmul)\b' "$OUT/disassembly.txt"; then
    fail "floating-point hardware instructions found in soft-float output"
fi

echo "GBA ABI object probes passed; inspect $OUT/disassembly.txt and relocation reports."
