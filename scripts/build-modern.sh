#!/bin/sh
set -eu

POKE_SRC=${1:-vendor/pokeemerald}
TCC_GBA_BIN=${2:-build/tcc-gba/bin/tcc}
ROOT=$(CDPATH= cd -- "$(dirname -- "$0")/.." && pwd)
case "$TCC_GBA_BIN" in /*) ;; *) TCC_GBA_BIN="$ROOT/$TCC_GBA_BIN" ;; esac

if [ ! -f "$POKE_SRC/Makefile" ]; then
    echo "pokeemerald source not found at $POKE_SRC; run 'make pokeemerald' first." >&2
    exit 1
fi
if [ ! -x "$TCC_GBA_BIN" ]; then
    cat >&2 <<EOF
GBA-targeting TinyCC not found at $TCC_GBA_BIN.

The native TinyCC build is not a substitute for an ARM7TDMI compiler.
Build the dedicated GBA target after implementing the Thumb-1 backend and
soft-float ABI. This script will not fall back to arm-none-eabi-gcc.
EOF
    exit 2
fi

# Modify the checked-out game source in place. The preparer is idempotent and
# checks the expected upstream Makefile block before changing anything.
python3 "$ROOT/scripts/prepare-pokeemerald.py" "$POKE_SRC/Makefile"

(
    cd "$POKE_SRC"
    TCC_GBA_BIN="$(cd "$(dirname "$TCC_GBA_BIN")" && pwd)/$(basename "$TCC_GBA_BIN")" \
        make modern
)
