#!/bin/sh
# Compatibility entry point. New builds explicitly distinguish bootstrap
# compiler use from the subsequent TCC self-host stage.
set -eu
ROOT=$(CDPATH= cd -- "$(dirname -- "$0")/.." && pwd)
TCC_SRC=${1:-vendor/tcc}
PREFIX=${2:-"$ROOT/build/tcc-bootstrap"}
BOOTSTRAP_CC=${BOOTSTRAP_CC:-${CC:-}}
exec sh "$ROOT/scripts/bootstrap-tcc.sh" "$TCC_SRC" "$PREFIX" "$BOOTSTRAP_CC"
