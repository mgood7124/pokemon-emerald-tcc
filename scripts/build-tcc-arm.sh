#!/bin/sh
set -eu

TCC_SRC=${1:-vendor/tcc}
if [ ! -f "$TCC_SRC/Makefile" ] || [ ! -f "$TCC_SRC/config.mak" ]; then
    echo "Configured TinyCC source not found at $TCC_SRC; run 'make tcc' first." >&2
    exit 1
fi

# TinyCC's ARM backend currently emits ARM-state code. Build its experimental
# ARM/FPA cross target as a backend smoke test only; this is NOT Thumb support
# and must never be used as a substitute for pokeemerald's modern compiler.
make -C "$TCC_SRC" -j"$(getconf _NPROCESSORS_ONLN 2>/dev/null || echo 2)" cross-arm-fpa

ARM_TCC="$TCC_SRC/arm-fpa-tcc"
if [ ! -x "$ARM_TCC" ]; then
    echo "Expected cross compiler was not produced: $ARM_TCC" >&2
    exit 1
fi

TMPDIR_TEST=$(mktemp -d "${TMPDIR:-/tmp}/tcc-arm-smoke.XXXXXX")
trap 'rm -rf "$TMPDIR_TEST"' EXIT HUP INT TERM
cat > "$TMPDIR_TEST/smoke.c" <<'EOF'
typedef unsigned int u32;
static u32 add(u32 a, u32 b) { return a + b; }
u32 smoke(u32 x) { return add(x, 7) ^ 0x12345678u; }
EOF

"$ARM_TCC" -c -o "$TMPDIR_TEST/smoke.o" "$TMPDIR_TEST/smoke.c"
if ! readelf -h "$TMPDIR_TEST/smoke.o" | grep -q 'Machine:.*ARM'; then
    echo "TinyCC cross compiler did not emit an ARM ELF object." >&2
    exit 1
fi

echo "TinyCC ARM backend smoke test passed (ARM-state object only)."
echo "This does not validate ARMv4T Thumb code generation or the modern ROM build."
