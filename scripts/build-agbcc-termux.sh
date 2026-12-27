#!/bin/sh
# Build pret/agbcc on the Termux host and install it into a pokeemerald checkout.
set -eu

ROOT=$(CDPATH= cd -- "$(dirname -- "$0")/.." && pwd)
AGBCC_DIR=${AGBCC_DIR:-$ROOT/vendor/agbcc}
POKEEMERALD_DIR=${POKEEMERALD_DIR:-$ROOT/vendor/pokeemerald}
AGBCC_URL=${AGBCC_URL:-https://github.com/pret/agbcc.git}
CC=${CC:-clang}
CXX=${CXX:-clang++}
AGBCC_BUILD_HOST=${AGBCC_BUILD_HOST:-}

if [ -n "${DEVKITARM:-}" ] && [ -d "$DEVKITARM/bin" ]; then
    PATH="$DEVKITARM/bin:$PATH"
    export PATH
fi

die() {
    echo "agbcc-termux: $*" >&2
    exit 1
}

note() {
    echo "agbcc-termux: $*"
}

[ -n "${PREFIX:-}" ] || note "PREFIX is unset; continuing as a generic POSIX host."
command -v git >/dev/null 2>&1 || die "git is required"
command -v make >/dev/null 2>&1 || die "make is required"
command -v python3 >/dev/null 2>&1 || die "python3 is required"
command -v "$CC" >/dev/null 2>&1 || die "C compiler '$CC' not found"
command -v "$CXX" >/dev/null 2>&1 || die "C++ compiler '$CXX' not found"
[ -d "$POKEEMERALD_DIR" ] || die "pokeemerald checkout not found at $POKEEMERALD_DIR (run make pokeemerald first)"

if [ ! -d "$AGBCC_DIR/.git" ]; then
    mkdir -p "$(dirname "$AGBCC_DIR")"
    git clone --depth 1 "$AGBCC_URL" "$AGBCC_DIR"
fi
[ -f "$AGBCC_DIR/build.sh" ] || die "not an agbcc source checkout: $AGBCC_DIR"

# The upstream script has a bash-only '&>' redirection despite using /bin/sh.
# It also hard-codes an i386 Linux build host for agbcc_arm, which is wrong on
# Android ARM devices. Patch only these host-build assumptions, idempotently.
python3 - "$AGBCC_DIR/build.sh" <<'PY'
from pathlib import Path
import sys

path = Path(sys.argv[1])
text = path.read_text()
text = text.replace(
    'command -v arm-none-eabi-as &> /dev/null',
    'command -v arm-none-eabi-as >/dev/null 2>&1',
)
text = text.replace(
    'command -v arm-none-eabi-ar &> /dev/null',
    'command -v arm-none-eabi-ar >/dev/null 2>&1',
)
old = 'cd gcc_arm && ./configure --target=arm-elf --host=i386-linux-gnu && make cc1 && cd ..'
new = 'cd gcc_arm && ./configure --build="$AGBCC_BUILD_HOST" --host="$AGBCC_BUILD_HOST" --target=arm-elf && make cc1 && cd ..'
if old in text:
    text = text.replace(old, new)
elif new not in text:
    raise SystemExit("unsupported agbcc build.sh: expected gcc_arm configure command was not found")
path.write_text(text)

# The bundled 1998-era config.sub predates AArch64. Add just the native
# architecture alias needed for the build-host triplet; target remains arm-elf.
config_sub = path.parent / "gcc_arm" / "config.sub"
if config_sub.exists():
    sub = config_sub.read_text()
    old_cpu = "tahoe | i860 | m32r | m68k | m68000 | m88k | ns32k | arc | arm \\\\"
    new_cpu = "tahoe | i860 | m32r | m68k | m68000 | m88k | ns32k | arc | arm | aarch64 \\\\"
    if old_cpu in sub:
        sub = sub.replace(old_cpu, new_cpu, 1)
    old_vendor = "| sparclite-* | pdp11-* | sh-* | powerpc-* | powerpcle-* \\\\"
    new_vendor = "| sparclite-* | pdp11-* | sh-* | powerpc-* | powerpcle-* | aarch64-* \\\\"
    if old_vendor in sub:
        sub = sub.replace(old_vendor, new_vendor, 1)
    config_sub.write_text(sub)
PY

if [ -z "$AGBCC_BUILD_HOST" ]; then
    case "$(uname -m)" in
        aarch64|arm64) AGBCC_BUILD_HOST=aarch64-unknown-linux-gnu ;;
        armv7l|armv8l) AGBCC_BUILD_HOST=arm-unknown-linux-gnueabihf ;;
        x86_64|amd64) AGBCC_BUILD_HOST=x86_64-pc-linux-gnu ;;
        i?86) AGBCC_BUILD_HOST=i686-pc-linux-gnu ;;
        *) die "unsupported host architecture '$(uname -m)'; set AGBCC_BUILD_HOST explicitly" ;;
    esac
fi
export AGBCC_BUILD_HOST CC CXX
(cd "$AGBCC_DIR/gcc_arm" && sh ./config.sub "$AGBCC_BUILD_HOST" >/dev/null) || die "legacy config.sub cannot canonicalize host $AGBCC_BUILD_HOST; set AGBCC_BUILD_HOST to a supported native-host triplet or use proot-distro"

# agbcc's own build requires target binutils, even though its C compiler runs
# natively on the Android host.
command -v arm-none-eabi-as >/dev/null 2>&1 || die "arm-none-eabi-as missing; install/provide ARM bare-metal binutils"
command -v arm-none-eabi-ar >/dev/null 2>&1 || die "arm-none-eabi-ar missing; install/provide ARM bare-metal binutils"

note "Building upstream agbcc with CC=$CC CXX=$CXX host=$AGBCC_BUILD_HOST"
note "The legacy GCC bootstrap is intentionally serial in upstream build.sh and may take a while."
(
    cd "$AGBCC_DIR"
    sh ./build.sh
    sh ./install.sh "$POKEEMERALD_DIR"
)

for file in agbcc old_agbcc agbcc_arm; do
    [ -x "$POKEEMERALD_DIR/tools/agbcc/bin/$file" ] || die "installation missing $file"
done
[ -s "$POKEEMERALD_DIR/tools/agbcc/lib/libgcc.a" ] || die "installation missing libgcc.a"
[ -s "$POKEEMERALD_DIR/tools/agbcc/lib/libc.a" ] || die "installation missing libc.a"

note "AGBCC installed into $POKEEMERALD_DIR/tools/agbcc"
