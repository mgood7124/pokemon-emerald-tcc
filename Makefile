SHELL := /bin/sh

POKEEMERALD_URL ?= https://github.com/pret/pokeemerald.git
AGBCC_DIR := vendor/agbcc
TCC_URL ?= https://github.com/TinyCC/tinycc.git
MGBA_URL ?= https://github.com/mgba-emu/mgba.git
POKEEMERALD_DIR := vendor/pokeemerald
POKEEMERALD_TCC_DIR := work/pokeemerald-tcc
TCC_DIR := vendor/tcc
TCC_PREFIX := $(CURDIR)/build/tcc-host
TCC_GBA_PREFIX := $(CURDIR)/build/tcc-gba
MGBA_DIR := vendor/mgba
MGBA_BUILD := $(CURDIR)/build/mgba

.PHONY: all setup pokeemerald agbcc prepare-pokeemerald emerald-copy baseline-rom verify-rom tcc-source tcc tcc-arm tcc-gba-check test mgba-source mgba run-mgba modern clean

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

# Verify original source against upstream rom.sha1, then build the separate
# modified copy using the modern TinyCC integration.
verify-rom: agbcc
	sh ./scripts/verify-rom-builds.sh "$(POKEEMERALD_DIR)" "$(POKEEMERALD_TCC_DIR)" "build/upstream-rom.json"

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
modern: verify-rom

clean:
	rm -rf build
