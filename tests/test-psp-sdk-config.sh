#!/bin/sh
set -eu
TMP=$(mktemp -d "${TMPDIR:-/tmp}/pspsdk-config.XXXXXX")
trap 'rm -rf "$TMP"' EXIT HUP INT TERM
mkdir -p "$TMP/sdk/include" "$TMP/sdk/lib"
: > "$TMP/sdk/lib/libc.a"; : > "$TMP/sdk/lib/libm.a"; : > "$TMP/sdk/lib/libpspuser.a"; : > "$TMP/sdk/lib/crt0.o"
OUT=$(PSPSDK_ROOT="$TMP/sdk" sh ./scripts/psp-sdk-config.sh)
printf '%s\n' "$OUT" | grep -F -- "-I$TMP/sdk/include" >/dev/null
printf '%s\n' "$OUT" | grep -F -- "-L$TMP/sdk/lib" >/dev/null
if PSPSDK_ROOT="$TMP/missing" sh ./scripts/psp-sdk-config.sh >/dev/null 2>&1; then exit 1; fi
echo "PSPSDK configuration tests passed"
