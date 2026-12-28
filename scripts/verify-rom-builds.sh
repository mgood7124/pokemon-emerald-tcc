#!/bin/sh
set -eu
ROOT=$(CDPATH= cd -- "$(dirname -- "$0")/.." && pwd)
BASELINE_SRC=${1:-$ROOT/vendor/pokeemerald}
MODIFIED_SRC=${2:-$ROOT/work/pokeemerald-tcc}
MANIFEST=${3:-$ROOT/build/upstream-rom.json}
TCC_GBA_BIN=${TCC_GBA_BIN:-$ROOT/build/tcc-gba/bin/tcc}

[ -f "$BASELINE_SRC/Makefile" ] || { echo "missing pristine baseline: $BASELINE_SRC" >&2; exit 2; }
[ -f "$BASELINE_SRC/rom.sha1" ] || { echo "upstream rom.sha1 is missing" >&2; exit 2; }
[ -d "$BASELINE_SRC/.git" ] || { echo "baseline must be original git checkout" >&2; exit 2; }
command -v sha1sum >/dev/null 2>&1 || command -v shasum >/dev/null 2>&1 || {
    echo "sha1sum or shasum is required (available in Termux coreutils)" >&2
    exit 2
}
SHA1_CMD=$(command -v sha1sum || command -v shasum)

# Validate the untouched, original agbcc build against pret's published ROM.
(
    cd "$BASELINE_SRC"
    git diff --quiet
    git diff --cached --quiet
    make compare
    git diff --quiet
    git diff --cached --quiet
)
BASELINE_ROM="$BASELINE_SRC/pokeemerald.gba"
[ -f "$BASELINE_ROM" ] || { echo "upstream ROM not found: $BASELINE_ROM" >&2; exit 1; }
(
    cd "$BASELINE_SRC"
    "$SHA1_CMD" -c rom.sha1
)
BASELINE_SHA1=$("$SHA1_CMD" "$BASELINE_ROM" | awk '{print $1}')
BASELINE_COMMIT=$(git -C "$BASELINE_SRC" rev-parse HEAD)
mkdir -p "$(dirname "$MANIFEST")"
python3 - "$MANIFEST" "$BASELINE_SHA1" "$BASELINE_COMMIT" <<'PY'
import json, pathlib, sys
path, digest, commit = sys.argv[1:]
pathlib.Path(path).write_text(json.dumps({
    "algorithm": "sha1",
    "expected_upstream_sha1": digest,
    "rom": "pokeemerald.gba",
    "pokeemerald_commit": commit,
    "verification": "upstream pret/pokeemerald rom.sha1 via make compare",
}, indent=2) + "\n")
PY
echo "PASS: pristine original build matches pret/pokeemerald rom.sha1 ($BASELINE_SHA1)"

# The modified game deliberately uses the modern build path and is isolated
# from the pristine original tree. Its modern ROM is not comparable to the
# original agbcc ROM hash because it is a different build configuration.
python3 "$ROOT/scripts/copy-emerald.py" "$BASELINE_SRC" "$MODIFIED_SRC"
python3 "$ROOT/scripts/prepare-pokeemerald.py" "$MODIFIED_SRC/Makefile"
[ -x "$TCC_GBA_BIN" ] || {
    echo "missing GBA TinyCC compiler: $TCC_GBA_BIN" >&2
    echo "Original ROM verified; modified modern build is pending." >&2
    exit 2
}
(
    cd "$MODIFIED_SRC"
    TCC_GBA_BIN="$TCC_GBA_BIN" make modern
)
MODERN_ROM="$MODIFIED_SRC/pokeemerald_modern.gba"
[ -s "$MODERN_ROM" ] || { echo "modern TinyCC ROM missing or empty: $MODERN_ROM" >&2; exit 1; }
echo "PASS: modified Emerald modern build produced $MODERN_ROM"
