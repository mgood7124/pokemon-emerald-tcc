#!/bin/sh
set -eu
ROOT=$(CDPATH= cd -- "$(dirname -- "$0")/.." && pwd)
TMP=$(mktemp -d "${TMPDIR:-/tmp}/tcc-emerald-rule.XXXXXX")
trap 'rm -rf "$TMP"' EXIT HUP INT TERM
mkdir -p "$TMP/src" "$TMP/tools"
printf '%s\n' 'int probe(void) { return 42; }' > "$TMP/src/probe.c"
cat > "$TMP/tools/tcc" <<'EOF'
#!/bin/sh
set -eu
printf '%s\n' "$*" >> "$TCC_LOG"
if [ "${1:-}" = -E ]; then
    [ "${FAIL_TCC_STAGE:-}" != E ] || exit 41
    for last do :; done
    cat "$last"
    exit 0
fi
[ "${FAIL_TCC_STAGE:-}" != C ] || exit 42
out=
while [ "$#" -gt 0 ]; do
    if [ "$1" = -o ]; then shift; out=$1; fi
    shift
done
[ -n "$out" ] || exit 3
mkdir -p "$(dirname "$out")"
printf '%s\n' 'mock object' > "$out"
EOF
cat > "$TMP/tools/preproc" <<'EOF'
#!/bin/sh
set -eu
[ "${FAIL_PREPROC:-0}" != 1 ] || exit 43
cat
EOF
chmod +x "$TMP/tools/tcc" "$TMP/tools/preproc"
cat > "$TMP/Makefile" <<'EOF'
C_OBJS := build/modern/src/probe.o
OBJS := $(C_OBJS) build/modern/asm/probe.o
C_BUILDDIR := build/modern
C_SUBDIR := .
CPPFLAGS :=
ASSETS_DIR_NAME := assets
PREPROC := $(PREPROC_BIN)
include $(TCC_RULES)
build/modern/asm/probe.o:
	@mkdir -p $(@D)
	@echo "mock assembly object" > $@
EOF
export TCC_LOG="$TMP/tcc.log"
export TCC_RULES="$ROOT/make/tcc-compile-only.mk"
export PREPROC_BIN="$TMP/tools/preproc"
make -s -C "$TMP" -f Makefile TCC="$TMP/tools/tcc" tcc-objects
test -s "$TMP/build/modern/src/probe.o"
test -s "$TMP/build/modern/src/probe.i"
test -s "$TMP/build/modern/asm/probe.o"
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

# Each failed stage must fail Make and must not publish a partial object.
rm -f "$TMP/build/modern/src/probe.o" "$TMP/build/modern/src/probe.i"
if FAIL_TCC_STAGE=E make -s -C "$TMP" -f Makefile TCC="$TMP/tools/tcc" tcc-objects; then
    echo "TCC preprocessing failure was ignored" >&2; exit 1
fi
test ! -e "$TMP/build/modern/src/probe.o"
test ! -e "$TMP/build/modern/src/probe.i"
if FAIL_PREPROC=1 make -s -C "$TMP" -f Makefile TCC="$TMP/tools/tcc" tcc-objects; then
    echo "asset preprocessing failure was ignored" >&2; exit 1
fi
test ! -e "$TMP/build/modern/src/probe.o"
test ! -e "$TMP/build/modern/src/probe.i"
if FAIL_TCC_STAGE=C make -s -C "$TMP" -f Makefile TCC="$TMP/tools/tcc" tcc-objects; then
    echo "TCC compilation failure was ignored" >&2; exit 1
fi
test ! -e "$TMP/build/modern/src/probe.o"
test ! -e "$TMP/build/modern/src/probe.i"
echo "TCC Emerald full-object rule: C objects use TCC, non-C objects remain in graph, incremental rebuild and stage-failure checks passed."
