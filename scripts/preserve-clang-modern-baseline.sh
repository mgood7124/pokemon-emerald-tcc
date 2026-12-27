#!/bin/sh
# Preserve the user's existing Clang-built modern Emerald artifacts.
set -eu
OUT=${1:-build/clang-baseline}
ROM=${CLANG_BASELINE_ROM:-}
ELF=${CLANG_BASELINE_ELF:-}
MAP=${CLANG_BASELINE_MAP:-}
[ -s "$ROM" ] || { echo "Set CLANG_BASELINE_ROM to the existing Clang make modern ROM" >&2; exit 2; }
[ -s "$ELF" ] || { echo "Set CLANG_BASELINE_ELF to the matching modern ELF" >&2; exit 2; }
[ -s "$MAP" ] || { echo "Set CLANG_BASELINE_MAP to the matching linker map" >&2; exit 2; }
command -v sha256sum >/dev/null 2>&1 || { echo "sha256sum is required" >&2; exit 2; }
mkdir -p "$OUT"
cp "$ROM" "$OUT/pokeemerald_clang.gba"
cp "$ELF" "$OUT/pokeemerald_clang.elf"
cp "$MAP" "$OUT/pokeemerald_clang.map"
ROM_SHA=$(sha256sum "$OUT/pokeemerald_clang.gba" | awk '{print $1}')
ELF_SHA=$(sha256sum "$OUT/pokeemerald_clang.elf" | awk '{print $1}')
MAP_SHA=$(sha256sum "$OUT/pokeemerald_clang.map" | awk '{print $1}')
python3 - "$OUT/manifest.json" "$ROM_SHA" "$ELF_SHA" "$MAP_SHA" <<'PY'
import json, pathlib, sys
path, rom, elf, map_ = sys.argv[1:]
pathlib.Path(path).write_text(json.dumps({
  "baseline": "existing Clang-built make modern output",
  "compiler_selection": "CC=clang make modern",
  "rom": {"file": "pokeemerald_clang.gba", "sha256": rom},
  "elf": {"file": "pokeemerald_clang.elf", "sha256": elf},
  "map": {"file": "pokeemerald_clang.map", "sha256": map_},
  "upstream_rom_sha1_applicable": False,
  "note": "Built from a modified source tree; this is a project baseline, not the pristine upstream ROM."
}, indent=2) + "\\n")
PY
echo "Clang modern baseline preserved in $OUT"
echo "ROM SHA-256: $ROM_SHA"
