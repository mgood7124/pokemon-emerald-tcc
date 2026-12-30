#!/bin/sh
set -eu
TCC=${1:-build/tcc-arm/bin/tcc}
ROOT=$(CDPATH= cd -- "$(dirname -- "$0")/.." && pwd)
TMP=${TMPDIR:-/tmp}/tcc-arm-thumb-mode-$$
trap 'rm -rf "$TMP"' EXIT HUP INT TERM
mkdir -p "$TMP"
cat > "$TMP/probe.c" <<'EOF'
unsigned thumb_mode_probe(unsigned value)
{
    return value + 1;
}
EOF
if "$TCC" -nostdinc -mthumb -c "$TMP/probe.c" -o "$TMP/thumb.o" >"$TMP/stdout" 2>"$TMP/stderr"; then
    echo "ERROR: -mthumb unexpectedly compiled C with the ARM-state backend" >&2
    exit 1
fi
grep -q "Thumb-1 C code generation is not yet supported" "$TMP/stderr" || {
    cat "$TMP/stderr" >&2
    echo "ERROR: missing explicit Thumb backend diagnostic" >&2
    exit 1
}
if test -e "$TMP/thumb.o"; then
    echo "ERROR: failed Thumb compilation left a partial object behind" >&2
    exit 1
fi
"$TCC" -nostdinc -marm -c "$TMP/probe.c" -o "$TMP/arm.o"
test -s "$TMP/arm.o"
python3 "$ROOT/tests/test-arm-codegen.py" "$TCC"
echo "ARM -mthumb fail-closed / -marm machine-code regression passed"
