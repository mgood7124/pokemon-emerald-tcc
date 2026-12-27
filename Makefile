SHELL := /bin/sh

POKEEMERALD_URL ?= https://github.com/pret/pokeemerald.git
AGBCC_DIR := vendor/agbcc
TCC_URL ?= https://github.com/TinyCC/tinycc.git
MGBA_URL ?= https://github.com/mgba-emu/mgba.git
POKEEMERALD_DIR := vendor/pokeemerald
POKEEMERALD_TCC_DIR := work/pokeemerald-tcc
TCC_DIR := vendor/tcc
TCC_PREFIX := $(CURDIR)/build/tcc-host
TCC_GBA_BIN ?= $(CURDIR)/build/tcc-gba/bin/tcc
TCC_GBA_PREFIX := $(CURDIR)/build/tcc-gba
MGBA_DIR := vendor/mgba
MGBA_BUILD := $(CURDIR)/build/mgba

.PHONY: all setup pokeemerald agbcc prepare-pokeemerald emerald-copy baseline-rom verify-rom clang-baseline tcc-modern tcc-source tcc tcc-arm tcc-gba-check test mgba-source mgba run-mgba modern clean

all: modern

setup: pokeemerald tcc-source

pokeemerald:
	@if [ ! -d "$(POKEEMERALD_DIR)/.git" ]; then \
		mkdir -p vendor; \
		git clone --depth 1 "$(POKEEMERALD_URL)" "$(POKEEMERALD_DIR)"; \
	else \
		echo "pokeemerald checkout already exists"; \
	fi

prepare-pokeemerald: emerald-copy
	python3 ./scripts/prepare-pokeemerald.py "$(POKEEMERALD_TCC_DIR)/Makefile"

emerald-copy: pokeemerald
	python3 ./scripts/copy-emerald.py "$(POKEEMERALD_DIR)" "$(POKEEMERALD_TCC_DIR)"

# The official pret checksum belongs to the original (non-modern) agbcc ROM.
agbcc: pokeemerald
	POKEEMERALD_DIR="$(CURDIR)/$(POKEEMERALD_DIR)" AGBCC_DIR="$(CURDIR)/$(AGBCC_DIR)" sh ./scripts/build-agbcc-termux.sh

baseline-rom: agbcc
	cd "$(POKEEMERALD_DIR)" && make compare

# Preserve the already-built modified-source Clang modern ROM as the comparison baseline.
# Supply CLANG_BASELINE_ROM, CLANG_BASELINE_ELF and CLANG_BASELINE_MAP.
clang-baseline:
	sh ./scripts/preserve-clang-modern-baseline.sh build/clang-baseline

# Build the same modified source tree with TCC; never recreate or overwrite that tree.
tcc-modern: clang-baseline
	@test -n "$(MODIFIED_SOURCE_DIR)" || { echo "Set MODIFIED_SOURCE_DIR to the edited Emerald source tree" >&2; exit 2; }
	@test -x "$(TCC_GBA_BIN)" || { echo "Set TCC_GBA_BIN to the GBA TinyCC compiler" >&2; exit 2; }
	cd "$(MODIFIED_SOURCE_DIR)" && TCC_GBA_BIN="$(TCC_GBA_BIN)" make modern
	@echo "TCC output: $(MODIFIED_SOURCE_DIR)/pokeemerald_modern.gba"

# Independent optional upstream retail-ROM checksum test.
verify-rom: baseline-rom

mgba-source:
	@if [ ! -d "$(MGBA_DIR)/.git" ]; then \
		mkdir -p vendor; \
		git clone --depth 1 "$(MGBA_URL)" "$(MGBA_DIR)"; \
	else \
		echo "mGBA source checkout already exists"; \
	fi

mgba: mgba-source
	cmake -S "$(MGBA_DIR)" -B "$(MGBA_BUILD)" -DBUILD_QT=OFF -DBUILD_SDL=ON -DBUILD_LIBRETRO=OFF -DBUILD_TEST=OFF
	cmake --build "$(MGBA_BUILD)" --parallel

run-mgba: mgba
	sh ./scripts/run-mgba.sh "$(ROM)"

tcc-source:
	@if [ ! -d "$(TCC_DIR)/.git" ]; then \
		mkdir -p vendor; \
		git clone --depth 1 "$(TCC_URL)" "$(TCC_DIR)"; \
	else \
		echo "TinyCC checkout already exists"; \
	fi

tcc: tcc-source
	sh ./scripts/build-tcc.sh "$(TCC_DIR)" "$(TCC_PREFIX)"

# Existing TinyCC ARM-state backend only; not a GBA Thumb compiler.
tcc-arm: tcc
	sh ./scripts/build-tcc-arm.sh "$(TCC_DIR)"

tcc-gba-check: tcc-source
	sh ./tests/tcc-gba/run.sh

test:
	python3 -m unittest discover -s tests -v

# The modified Emerald build uses make modern, never the original agbcc path.
modern: tcc-modern

clean:
	rm -rf build
