#!/bin/sh
set -eu
ROOT=$(CDPATH= cd -- "$(dirname -- "$0")/.." && pwd)
BASELINE_SRC=${1:-$ROOT/vendor/pokeemerald}
MODIFIED_SRC=${2:-$ROOT/work/pokeemerald-tcc}
MANIFEST=${3:-$ROOT/build/baseline-rom.json}
ROM_NAME=${ROM_NAME:-pokeemerald_modern.gba}
ARM_PREFIX=${ARM_PREFIX:-arm-none-eabi-}

command -v sha256sum >/dev/null 2>&1 || { echo "sha256sum is required" >&2; exit 2; }
[ -f "$BASELINE_SRC/Makefile" ] || { echo "missing pristine baseline: $BASELINE_SRC" >&2; exit 2; }
[ -d "$BASELINE_SRC/.git" ] || { echo "baseline must be original git checkout" >&2; exit 2; }

(
    cd "$BASELINE_SRC"
    git diff --quiet
    git diff --cached --quiet
    make modern
    git diff --quiet
    git diff --cached --quiet
)
BASELINE_ROM="$BASELINE_SRC/$ROM_NAME"
[ -f "$BASELINE_ROM" ] || { echo "baseline ROM not found: $BASELINE_ROM" >&2; exit 1; }
BASELINE_HASH=$(sha256sum "$BASELINE_ROM" | awk '{print $1}')
BASELINE_COMMIT=$(git -C "$BASELINE_SRC" rev-parse HEAD)
GCC_VERSION=$("${ARM_PREFIX}gcc" --version | head -n 1)
AS_VERSION=$("${ARM_PREFIX}as" --version | head -n 1)
LD_VERSION=$("${ARM_PREFIX}ld" --version | head -n 1)
mkdir -p "$(dirname "$MANIFEST")"
python3 - "$MANIFEST" "$BASELINE_HASH" "$BASELINE_COMMIT" "$ROM_NAME" "$GCC_VERSION" "$AS_VERSION" "$LD_VERSION" <<'PY'
import json, pathlib, sys
path, digest, commit, name, gcc, assembler, linker = sys.argv[1:]
pathlib.Path(path).write_text(json.dumps({
    "algorithm": "sha256",
    "rom": name,
    "sha256": digest,
    "pokeemerald_commit": commit,
    "baseline": "unmodified pret/pokeemerald checkout",
    "arm_gcc": gcc,
    "arm_as": assembler,
    "arm_ld": linker,
}, indent=2) + "\n")
PY
echo "Baseline ROM SHA-256: $BASELINE_HASH"

# Recreate the separate game tree from the still-pristine baseline.
python3 "$ROOT/scripts/copy-emerald.py" "$BASELINE_SRC" "$MODIFIED_SRC"
python3 "$ROOT/scripts/prepare-pokeemerald.py" "$MODIFIED_SRC/Makefile"
TCC_GBA_BIN=${TCC_GBA_BIN:-$ROOT/build/tcc-gba/bin/tcc}
[ -x "$TCC_GBA_BIN" ] || {
    echo "missing GBA TinyCC compiler: $TCC_GBA_BIN" >&2
    echo "Baseline and expected hash recorded; modified ROM build is pending." >&2
    exit 2
}
(
    cd "$MODIFIED_SRC"
    TCC_GBA_BIN="$TCC_GBA_BIN" make modern
)
TCC_ROM="$MODIFIED_SRC/$ROM_NAME"
[ -f "$TCC_ROM" ] || { echo "TCC ROM not found: $TCC_ROM" >&2; exit 1; }
TCC_HASH=$(sha256sum "$TCC_ROM" | awk '{print $1}')
EXPECTED=$(python3 -c 'import json,sys; print(json.load(open(sys.argv[1]))["sha256"])' "$MANIFEST")
printf 'Expected baseline SHA-256: %s\nTCC ROM SHA-256:            %s\n' "$EXPECTED" "$TCC_HASH"
[ "$TCC_HASH" = "$EXPECTED" ] || {
    echo "ROM hash mismatch: TinyCC output differs from pristine baseline" >&2
    exit 1
}
echo "PASS: TinyCC ROM is byte-identical to pristine baseline."
