#!/bin/sh
# Resolve the split PSPSDK/PSPDEV install layout without invoking SDK compilers.
set -eu
if [ -n "\${PSPSDK_ROOT:-}" ]; then
    SDK_ROOT=$PSPSDK_ROOT
elif [ -n "\${PSPDEV:-}" ]; then
    SDK_ROOT=$PSPDEV/psp/sdk
else
    echo "Set PSPSDK_ROOT (the .../psp/sdk prefix) or PSPDEV (the PSPDEV prefix)." >&2
    exit 2
fi
SDK_ROOT=$(CDPATH= cd -- "$SDK_ROOT" 2>/dev/null && pwd) || {
    echo "PSPSDK root does not exist: $SDK_ROOT" >&2; exit 2;
}
PSP_ROOT=$(dirname "$SDK_ROOT")
SDK_LIB=$SDK_ROOT/lib
SDK_INCLUDE=$SDK_ROOT/include
PSP_LIB=$PSP_ROOT/lib
[ -d "$SDK_INCLUDE" ] || { echo "Missing PSPSDK include/: $SDK_ROOT" >&2; exit 2; }
[ -d "$SDK_LIB" ] || { echo "Missing PSPSDK lib/: $SDK_ROOT" >&2; exit 2; }
[ -d "$PSP_LIB" ] || { echo "Missing PSPDEV runtime lib/: $PSP_ROOT" >&2; exit 2; }
for f in libpspuser.a libcglue.a; do
    [ -f "$SDK_LIB/$f" ] || { echo "Missing $SDK_LIB/$f; build/install PSPSDK." >&2; exit 2; }
done
for f in libc.a libm.a crt0.o crt0_prx.o; do
    [ -f "$PSP_LIB/$f" ] || { echo "Missing $PSP_LIB/$f; install PSPDEV toolchain/PSPSDK." >&2; exit 2; }
done
KIND=\${PSP_OUTPUT_KIND:-elf}
case "$KIND" in
    elf) STARTUP=$PSP_LIB/crt0.o ;;
    prx) STARTUP=$PSP_LIB/crt0_prx.o ;;
    *) echo "PSP_OUTPUT_KIND must be elf or prx (got: $KIND)." >&2; exit 2 ;;
esac
printf '%s\n' "-I$SDK_INCLUDE" "-L$SDK_LIB" "-L$PSP_LIB" \
    "$STARTUP" "$PSP_LIB/libc.a" "$PSP_LIB/libm.a" \
    "$SDK_LIB/libpspuser.a" "$SDK_LIB/libcglue.a"
