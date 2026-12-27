#!/bin/sh
# Stage 1: bootstrap a native TinyCC using an explicitly selected host compiler.
# This is the only stage permitted to use GCC, Clang, or another host compiler.
set -eu

TCC_SRC=${1:-vendor/tcc}
PREFIX=${2:-"$(pwd)/build/tcc-bootstrap"}
BOOTSTRAP_CC=${3:-${BOOTSTRAP_CC:-}}
ROOT=$(CDPATH= cd -- "$(dirname -- "$0")/.." && pwd)

[ -f "$TCC_SRC/configure" ] || {
    echo "TinyCC source not found at $TCC_SRC; run 'make tcc-source' first." >&2
    exit 1
}
[ -n "$BOOTSTRAP_CC" ] || {
    echo "Set BOOTSTRAP_CC to an existing host compiler (for example clang or gcc)." >&2
    exit 2
}
command -v "$BOOTSTRAP_CC" >/dev/null 2>&1 || {
    echo "Bootstrap compiler not found: $BOOTSTRAP_CC" >&2
    exit 2
}

case "$TCC_SRC" in /*) ;; *) TCC_SRC="$ROOT/$TCC_SRC" ;; esac
case "$PREFIX" in /*) ;; *) PREFIX="$ROOT/$PREFIX" ;; esac

mkdir -p "$PREFIX"
cd "$TCC_SRC"
CC="$BOOTSTRAP_CC" ./configure --prefix="$PREFIX"
make clean
make CC="$BOOTSTRAP_CC" -j"$(getconf _NPROCESSORS_ONLN 2>/dev/null || echo 2)"
make install
test -x "$PREFIX/bin/tcc"
"$PREFIX/bin/tcc" -v
printf '%s\n' "Bootstrap TCC installed at $PREFIX/bin/tcc"
