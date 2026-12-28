#!/bin/sh
# Configure a native TCC driver whose code-generation target is 32-bit ARM ELF.
# The native host compiler builds this executable; it is not an ARM compiler.
set -eu

TCC_SRC=${1:-vendor/tcc}
PREFIX=${2:-"$(pwd)/build/tcc-arm"}
BUILD_DIR=${3:-"$(pwd)/build/tcc-arm-cmake"}
BOOTSTRAP_CC=${4:-${BOOTSTRAP_CC:-}}

ROOT=$(CDPATH= cd -- "$(dirname -- "$0")/.." && pwd)
case "$TCC_SRC" in /*) ;; *) TCC_SRC="$ROOT/$TCC_SRC" ;; esac
case "$PREFIX" in /*) ;; *) PREFIX="$ROOT/$PREFIX" ;; esac
case "$BUILD_DIR" in /*) ;; *) BUILD_DIR="$ROOT/$BUILD_DIR" ;; esac

[ -f "$TCC_SRC/CMakeLists.txt" ] || {
    echo "TinyCC source not found at $TCC_SRC." >&2
    exit 1
}
for file in arm-gen.c arm-link.c arm-asm.c arm-tok.h; do
    [ -f "$TCC_SRC/libtcc/src/$file" ] || {
        echo "ARM backend is not vendored yet: missing libtcc/src/$file." >&2
        echo "Restore the missing backend file from the recorded upstream source before building ARM." >&2
        exit 2
    }
done
[ -n "$BOOTSTRAP_CC" ] || {
    echo "Set BOOTSTRAP_CC to an installed host compiler (clang or gcc)." >&2
    exit 2
}
command -v "$BOOTSTRAP_CC" >/dev/null 2>&1 || {
    echo "Bootstrap compiler not found: $BOOTSTRAP_CC" >&2
    exit 2
}
command -v cmake >/dev/null 2>&1 || {
    echo "CMake is required to configure the ARM-target TCC driver." >&2
    exit 2
}

cmake -S "$TCC_SRC" -B "$BUILD_DIR" \
    -DCMAKE_C_COMPILER="$BOOTSTRAP_CC" \
    -DCMAKE_BUILD_TYPE=Release \
    -DCMAKE_INSTALL_PREFIX="$PREFIX" \
    -DTCC_TARGET=ARM \
    -DTCC_TARGET_OS=ELF \
    -DTCC_ARM_CPU_VERSION=4 \
    -DTCC_BUILD_RUNTIME=OFF
cmake --build "$BUILD_DIR" --parallel
cmake --install "$BUILD_DIR"
test -x "$PREFIX/bin/tcc"
"$PREFIX/bin/tcc" -v
printf '%s\n' "ARM-target TCC driver installed at $PREFIX/bin/tcc"
printf '%s\n' "Note: the current upstream ARM backend is ARM-state; Thumb-1 remains a separate requirement."
