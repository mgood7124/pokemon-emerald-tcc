#!/bin/sh
set -eu
TMP=$(mktemp -d "\${TMPDIR:-/tmp}/pspsdk-config.XXXXXX")
trap 'rm -rf "$TMP"' EXIT HUP INT TERM
mkdir -p "$TMP/psp/sdk/include" "$TMP/psp/sdk/lib" "$TMP/psp/lib"
for f in libpspuser.a libcglue.a; do : > "$TMP/psp/sdk/lib/$f"; done
for f in libc.a libm.a crt0.o crt0_prx.o; do : > "$TMP/psp/lib/$f"; done
OUT=$(PSPSDK_ROOT="$TMP/psp/sdk" sh ./scripts/psp-sdk-config.sh)
printf '%s\n' "$OUT" | grep -F -- "-I$TMP/psp/sdk/include" >/dev/null
printf '%s\n' "$OUT" | grep -F -- "-L$TMP/psp/sdk/lib" >/dev/null
printf '%s\n' "$OUT" | grep -F -- "-L$TMP/psp/lib" >/dev/null
printf '%s\n' "$OUT" | grep -F -- "$TMP/psp/lib/crt0.o" >/dev/null
PRX=$(PSPSDK_ROOT="$TMP/psp/sdk" PSP_OUTPUT_KIND=prx sh ./scripts/psp-sdk-config.sh)
printf '%s\n' "$PRX" | grep -F -- "$TMP/psp/lib/crt0_prx.o" >/dev/null
FALLBACK=$(PSPDEV="$TMP" sh ./scripts/psp-sdk-config.sh)
printf '%s\n' "$FALLBACK" | grep -F -- "$TMP/psp/sdk/include" >/dev/null
if PSPSDK_ROOT="$TMP/missing" sh ./scripts/psp-sdk-config.sh >/dev/null 2>&1; then exit 1; fi
if PSPSDK_ROOT="$TMP/psp/sdk" PSP_OUTPUT_KIND=bad sh ./scripts/psp-sdk-config.sh >/dev/null 2>&1; then exit 1; fi
echo "PSPSDK configuration tests passed"
