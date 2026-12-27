#!/bin/sh
# Audit a recorded production build log for forbidden external toolchain use.
# This does not prove a build is correct; it detects common hidden dependencies.
set -eu

LOG=${1:-}
[ -n "$LOG" ] && [ -f "$LOG" ] || {
    echo "Usage: $0 BUILD-LOG" >&2
    exit 2
}

if grep -Eiq '(^|[/[:space:]])(arm-none-eabi-(gcc|g\+\+|as|ld|ar|objcopy)|([[:space:]/]|^)(gcc|g\+\+|clang|clang\+\+|as|ld|ar|objcopy)([[:space:]]|$))' "$LOG"; then
    echo "Forbidden external compiler/assembler/linker/archive/objcopy command found:" >&2
    grep -Ein 'arm-none-eabi-(gcc|g\+\+|as|ld|ar|objcopy)|(^|[/[:space:]])(gcc|g\+\+|clang|clang\+\+|as|ld|ar|objcopy)([[:space:]]|$)' "$LOG" >&2 || true
    exit 1
fi
echo "No common external toolchain commands detected in $LOG"
