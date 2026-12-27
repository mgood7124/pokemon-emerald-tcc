#!/bin/sh
set -eu

TCC_GBA_BIN=${TCC_GBA_BIN:-}
if [ -z "$TCC_GBA_BIN" ] || [ ! -x "$TCC_GBA_BIN" ]; then
    echo "TCC_GBA_BIN must name the built GBA-targeting TinyCC executable." >&2
    exit 2
fi

# GCC cc1 defaults to assembler output. TinyCC is a driver, so request that
# same output mode explicitly and preserve the upstream cc1 argument stream.
exec "$TCC_GBA_BIN" -S "$@"
