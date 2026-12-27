SHELL := /bin/sh

POKEEMERALD_URL ?= https://github.com/pret/pokeemerald.git
AGBCC_DIR := vendor/agbcc
TCC_URL ?= https://github.com/TinyCC/tinycc.git
MGBA_URL ?= https://github.com/mgba-emu/mgba.git
POKEEMERALD_DIR := vendor/pokeemerald
POKEEMERALD_TCC_DIR := work/pokeemerald-tcc
TCC_DIR := vendor/tcc
TCC_BOOTSTRAP_PREFIX := $(CURDIR)/build/tcc-bootstrap
BOOTSTRAP_CC ?= $(shell command -v clang 2>/dev/null || command -v gcc 2>/dev/null || command -v cc 2>/dev/null)
TCC_GBA_BIN ?= $(CURDIR)/build/tcc-gba/bin/tcc
TCC_GBA_PREFIX := $(CURDIR)/build/tcc-gba
MGBA_DIR := vendor/mgba
MGBA_BUILD := $(CURDIR)/build/mgba

.PHONY: all setup pokeemerald agbcc prepare-pokeemerald emerald-copy baseline-rom verify-rom clang-baseline tcc-modern tcc-source tcc-bootstrap tcc tcc-arm tcc-gba-check tcc-production-audit test mgba-source mgba run-mgba modern clean

# Build a native TCC using the selected host compiler. No self-hosting stage.
all: tcc-bootstrap

setup: pokeemerald tcc-bootstrap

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

# GBA production build remains deliberately gated until TCC has real Thumb-1,
# ABI, integrated assembler, linker-script and ROM-image support. Never delegate
# to pokeemerald's make modern target: it may invoke external tools.
tcc-modern: tcc-bootstrap
	@echo "TCC-only Emerald production build is not yet implemented." >&2
	@echo "The current TCC ARM backend lacks the complete ARMv4T Thumb-1/ABI/assembler/linker path." >&2
	@echo "No external compiler, assembler or linker will be substituted." >&2
	@exit 2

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

# BOOTSTRAP_CC is used only to build the native TCC executable for this host.
# It is never used to compile, assemble, or link the Emerald production ROM.
tcc-bootstrap: tcc-source
	BOOTSTRAP_CC="$(BOOTSTRAP_CC)" sh ./scripts/bootstrap-tcc.sh "$(TCC_DIR)" "$(TCC_BOOTSTRAP_PREFIX)" "$(BOOTSTRAP_CC)"

tcc: tcc-bootstrap

# Existing TinyCC ARM-state backend only; not a GBA Thumb compiler.
tcc-arm: tcc
	sh ./scripts/build-tcc-arm.sh "$(TCC_DIR)"

tcc-gba-check: tcc-source
	sh ./tests/tcc-gba/run.sh

test:
	python3 -m unittest discover -s tests -v

TCC_BUILD_LOG ?= build/tcc-emerald-build.log
tcc-production-audit:
	sh ./scripts/check-tcc-production-deps.sh "$(TCC_BUILD_LOG)"

# The modified Emerald build uses make modern, never the original agbcc path.
modern: tcc-modern

clean:
	rm -rf build
