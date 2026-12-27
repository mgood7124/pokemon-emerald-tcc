#!/bin/sh
set -eu
ROOT=${PSPSDK_ROOT:-${PSPDEV:+$PSPDEV/psp}}
if [ -z "${ROOT:-}" ]; then echo "Set PSPSDK_ROOT or PSPDEV (expected \$PSPDEV/psp)." >&2; exit 2; fi
ROOT=$(CDPATH= cd -- "$ROOT" 2>/dev/null && pwd) || { echo "PSPSDK root does not exist: $ROOT" >&2; exit 2; }
[ -d "$ROOT/include" ] || { echo "Missing PSPSDK include/: $ROOT" >&2; exit 2; }
[ -d "$ROOT/lib" ] || { echo "Missing PSPSDK lib/: $ROOT" >&2; exit 2; }
for f in libc.a libm.a libpspuser.a; do [ -f "$ROOT/lib/$f" ] || { echo "Missing $ROOT/lib/$f; install PSPSDK first." >&2; exit 2; }; done
[ -f "$ROOT/lib/crt0.o" ] || { echo "Missing $ROOT/lib/crt0.o." >&2; exit 2; }
printf '%s\n' "-I$ROOT/include" "-L$ROOT/lib" "$ROOT/lib/crt0.o" "$ROOT/lib/libc.a" "$ROOT/lib/libm.a" "$ROOT/lib/libpspuser.a"
