#!/bin/sh
set -eu
TCC=${1:-build/tcc-arm/bin/tcc}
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
"$TCC" -nostdinc -marm -c "$TMP/probe.c" -o "$TMP/arm.o"
test -s "$TMP/arm.o"
echo "ARM -mthumb fail-closed / -marm regression passed"
