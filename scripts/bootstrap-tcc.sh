#!/bin/sh
# Build a native host TCC using CMake and an explicitly selected host compiler.
# This bootstrap compiler is never used for Emerald target objects.
set -eu

TCC_SRC=${1:-vendor/tcc}
PREFIX=${2:-"$(pwd)/build/tcc-bootstrap"}
BUILD_DIR=${3:-"$(pwd)/build/tcc-bootstrap-cmake"}
BOOTSTRAP_CC=${4:-${BOOTSTRAP_CC:-}}
ROOT=$(CDPATH= cd -- "$(dirname -- "$0")/.." && pwd)

case "$TCC_SRC" in /*) ;; *) TCC_SRC="$ROOT/$TCC_SRC" ;; esac
case "$PREFIX" in /*) ;; *) PREFIX="$ROOT/$PREFIX" ;; esac
case "$BUILD_DIR" in /*) ;; *) BUILD_DIR="$ROOT/$BUILD_DIR" ;; esac

[ -f "$TCC_SRC/CMakeLists.txt" ] || {
    echo "TinyCC source not found at $TCC_SRC; sources must be checked into vendor/tcc." >&2
    exit 1
}
[ -f "$TCC_SRC/UPSTREAM-REVISION" ] || {
    echo "Missing TinyCC provenance file: $TCC_SRC/UPSTREAM-REVISION" >&2
    exit 1
}
[ -n "$BOOTSTRAP_CC" ] || {
    echo "Set BOOTSTRAP_CC to an installed host compiler (clang or gcc)." >&2
    exit 2
}
command -v "$BOOTSTRAP_CC" >/dev/null 2>&1 || {
    echo "Bootstrap compiler not found: $BOOTSTRAP_CC" >&2
    exit 2
}
command -v cmake >/dev/null 2>&1 || {
    echo "CMake is required to bootstrap this TinyCC fork." >&2
    exit 2
}

mkdir -p "$BUILD_DIR" "$PREFIX"
cmake -S "$TCC_SRC" -B "$BUILD_DIR" \
    -DCMAKE_C_COMPILER="$BOOTSTRAP_CC" \
    -DCMAKE_CXX_COMPILER="${CXX:-c++}" \
    -DCMAKE_BUILD_TYPE=Release \
    -DCMAKE_INSTALL_PREFIX="$PREFIX"
cmake --build "$BUILD_DIR" --parallel
cmake --install "$BUILD_DIR"
test -x "$PREFIX/bin/tcc"
"$PREFIX/bin/tcc" -v
printf '%s\n' "Native bootstrap TCC installed at $PREFIX/bin/tcc"
