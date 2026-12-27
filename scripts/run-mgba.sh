#!/bin/sh
set -eu
ROM=${1:?Usage: run-mgba.sh path/to/rom.gba}
ROOT=$(CDPATH= cd -- "$(dirname -- "$0")/.." && pwd)
BIN=${MGBA_BIN:-$ROOT/build/mgba/mgba}
if [ ! -x "$BIN" ]; then
    echo "mGBA binary not found; run 'make mgba' or set MGBA_BIN." >&2
    exit 2
fi
exec "$BIN" "$ROM"
