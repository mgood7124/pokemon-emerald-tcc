#!/bin/sh
# Stage 2: use the bootstrapped TCC as the only compiler for a clean TCC rebuild.
set -eu

TCC_SRC=${1:-vendor/tcc}
BOOTSTRAP_TCC=${2:-build/tcc-bootstrap/bin/tcc}
PREFIX=${3:-"$(pwd)/build/tcc-selfhost"}
ROOT=$(CDPATH= cd -- "$(dirname -- "$0")/.." && pwd)

[ -f "$TCC_SRC/configure" ] || {
    echo "TinyCC source not found at $TCC_SRC; run 'make tcc-source' first." >&2
    exit 1
}
[ -x "$BOOTSTRAP_TCC" ] || {
    echo "Missing bootstrap TCC: $BOOTSTRAP_TCC; run 'make tcc-bootstrap' first." >&2
    exit 1
}

case "$TCC_SRC" in /*) ;; *) TCC_SRC="$ROOT/$TCC_SRC" ;; esac
case "$BOOTSTRAP_TCC" in /*) ;; *) BOOTSTRAP_TCC="$ROOT/$BOOTSTRAP_TCC" ;; esac
case "$PREFIX" in /*) ;; *) PREFIX="$ROOT/$PREFIX" ;; esac

WORK="$ROOT/build/tcc-selfhost-src"
rm -rf "$WORK"
mkdir -p "$WORK"
# A separate source copy prevents the bootstrap configuration from being
# overwritten and makes this a clean rebuild with TCC as CC.
cp -R "$TCC_SRC/." "$WORK/"
cd "$WORK"
CC="$BOOTSTRAP_TCC" ./configure --prefix="$PREFIX"
make clean
make CC="$BOOTSTRAP_TCC" -j"$(getconf _NPROCESSORS_ONLN 2>/dev/null || echo 2)"
make install

SELFHOST_TCC="$PREFIX/bin/tcc"
test -x "$SELFHOST_TCC"
"$SELFHOST_TCC" -v

TMP=$(mktemp -d "${TMPDIR:-/tmp}/tcc-selfhost.XXXXXX")
trap 'rm -rf "$TMP"' EXIT HUP INT TERM
cat > "$TMP/probe.c" <<'EOF'
int main(void) { return 0; }
EOF
"$SELFHOST_TCC" -o "$TMP/probe" "$TMP/probe.c"
"$TMP/probe"

printf '%s\n' "Self-hosted TCC built and executed successfully: $SELFHOST_TCC"
