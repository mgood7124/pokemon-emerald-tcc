#!/bin/sh
# Compile Emerald C translation units with TCC only (experimental ARM state).
set -eu
ROOT=$(CDPATH= cd -- "$(dirname -- "$0")/.." && pwd)
SOURCE_DIR=${1:-"$ROOT/work/pokeemerald-tcc"}
TCC_BIN=${TCC_GBA_BIN:-"$ROOT/build/tcc-arm/bin/tcc"}
JOBS=${JOBS:-$(getconf _NPROCESSORS_ONLN 2>/dev/null || echo 2)}
TCC_CFLAGS=${TCC_EMERALD_CFLAGS:--std=gnu89 -O0}
MAKE_REBUILD=
if [ "${TCC_FORCE_REBUILD:-0}" = 1 ]; then
    MAKE_REBUILD=-B
fi
[ -f "$SOURCE_DIR/Makefile" ] || {
    echo "Missing Emerald working tree: $SOURCE_DIR" >&2
    echo "Add the reviewed pristine source under pokeemerald, then run make emerald-copy." >&2
    exit 2
}
[ -x "$TCC_BIN" ] || {
    echo "Missing ARM-target TCC driver: $TCC_BIN" >&2
    echo "Run 'make tcc-arm' first." >&2
    exit 2
}
# MODERN=1 selects the modern source configuration and avoids AGBCC.
# NODEP/SETUP_PREREQS avoid dependency scanning and the default tools build;
# build the normal asset/preprocessor tools separately as required.
cd "$SOURCE_DIR"
make -f Makefile -f "$ROOT/make/tcc-compile-only.mk" \
    MODERN=1 NODEP=1 SETUP_PREREQS=1 TCC="$TCC_BIN" \
    TCC_EMERALD_CFLAGS="$TCC_CFLAGS" $MAKE_REBUILD -j"$JOBS" tcc-objects
