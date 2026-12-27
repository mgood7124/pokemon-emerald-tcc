#!/bin/sh
set -eu

POKE_SRC=${1:-vendor/pokeemerald}
TCC_BIN=${2:-build/tcc-host/bin/tcc}

if [ ! -f "$POKE_SRC/Makefile" ]; then
    echo "pokeemerald source not found at $POKE_SRC; run 'make pokeemerald' first." >&2
    exit 1
fi
if [ ! -x "$TCC_BIN" ]; then
    echo "Source-built TCC not found at $TCC_BIN; run 'make tcc' first." >&2
    exit 1
fi

cat >&2 <<'EOF'
Cannot build the modern ROM with upstream TinyCC yet.

pokeemerald's modern target requires ARM7TDMI/ARMv4T Thumb code generation
(-mthumb) and a GCC cc1-compatible compilation pipeline. The upstream TinyCC
ARM backend currently emits ARM-state code and does not implement that
interface. Building with it now would not be a valid make modern build.

Implement and validate the Thumb backend and the compiler driver integration
before enabling this target. This script intentionally does not fall back to
arm-none-eabi-gcc.
EOF
exit 2
