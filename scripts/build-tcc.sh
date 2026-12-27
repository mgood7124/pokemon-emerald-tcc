#!/bin/sh
set -eu

TCC_SRC=${1:-vendor/tcc}
PREFIX=${2:-"$(pwd)/build/tcc-host"}
ROOT=$(CDPATH= cd -- "$(dirname -- "$0")/.." && pwd)

if [ ! -f "$TCC_SRC/configure" ]; then
    echo "TinyCC source not found at $TCC_SRC; run 'make tcc-source' first." >&2
    exit 1
fi

mkdir -p "$PREFIX"
python3 "$ROOT/scripts/prepare-tcc.py" "$TCC_SRC/libtcc.c"
cd "$TCC_SRC"
./configure --prefix="$PREFIX"
make -j"$(getconf _NPROCESSORS_ONLN 2>/dev/null || echo 2)"
make install
"$PREFIX/bin/tcc" -v
