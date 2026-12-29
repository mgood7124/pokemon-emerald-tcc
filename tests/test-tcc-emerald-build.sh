#!/bin/sh
set -eu
ROOT=$(CDPATH= cd -- "$(dirname -- "$0")/.." && pwd)
TMP=$(mktemp -d "\${TMPDIR:-/tmp}/tcc-emerald-rule.XXXXXX")
trap 'rm -rf "$TMP"' EXIT HUP INT TERM
mkdir -p "$TMP/src" "$TMP/tools"
printf '%s\n' 'int probe(void) { return 42; }' > "$TMP/src/probe.c"
cat > "$TMP/tools/tcc" <<'EOF'
#!/bin/sh
set -eu
printf '%s\n' "$*" >> "$TCC_LOG"
if [ "\${1:-}" = -E ]; then
    for last do :; done
    cat "$last"
    exit 0
fi
out=
while [ "$#" -gt 0 ]; do
    if [ "$1" = -o ]; then shift; out=$1; fi
    shift
done
[ -n "$out" ] || exit 3
mkdir -p "$(dirname "$out")"
: > "$out"
EOF
chmod +x "$TMP/tools/tcc"
cat > "$TMP/Makefile" <<'EOF'
C_OBJS := build/modern/src/probe.o
C_BUILDDIR := build/modern
C_SUBDIR := src
CPPFLAGS :=
ASSETS_DIR_NAME := assets
PREPROC := cat
include $(TCC_RULES)
EOF
export TCC_LOG="$TMP/tcc.log"
export TCC_RULES="$ROOT/make/tcc-compile-only.mk"
make -s -C "$TMP" -f Makefile TCC="$TMP/tools/tcc" tcc-objects
test -s "$TMP/build/modern/src/probe.o"
test -s "$TMP/build/modern/src/probe.i"
first=$(wc -l < "$TCC_LOG")
[ "$first" -eq 2 ]
make -s -C "$TMP" -f Makefile TCC="$TMP/tools/tcc" tcc-objects
second=$(wc -l < "$TCC_LOG")
[ "$second" -eq "$first" ]
sleep 1
printf '\nint another(void) { return 7; }\n' >> "$TMP/src/probe.c"
make -s -C "$TMP" -f Makefile TCC="$TMP/tools/tcc" tcc-objects
third=$(wc -l < "$TCC_LOG")
[ "$third" -eq 4 ]
echo "TCC Emerald compile-only rule: initial, no-op incremental, and source-change builds passed."
