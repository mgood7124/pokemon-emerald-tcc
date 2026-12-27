SHELL := /bin/sh

POKEEMERALD_URL ?= https://github.com/pret/pokeemerald.git
TCC_URL ?= https://github.com/TinyCC/tinycc.git
MGBA_URL ?= https://github.com/mgba-emu/mgba.git
POKEEMERALD_DIR := vendor/pokeemerald
POKEEMERALD_TCC_DIR := work/pokeemerald-tcc
TCC_DIR := vendor/tcc
TCC_PREFIX := $(CURDIR)/build/tcc-host
TCC_GBA_PREFIX := $(CURDIR)/build/tcc-gba
MGBA_DIR := vendor/mgba
MGBA_BUILD := $(CURDIR)/build/mgba

.PHONY: all setup pokeemerald prepare-pokeemerald emerald-copy baseline-rom verify-rom tcc-source tcc tcc-arm tcc-gba-check test mgba-source mgba run-mgba modern clean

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

baseline-rom: pokeemerald
	mkdir -p build
	cd "$(POKEEMERALD_DIR)" && make modern
	sha256sum "$(POKEEMERALD_DIR)/pokeemerald_modern.gba" > build/baseline-rom.sha256

verify-rom: setup
	sh ./scripts/verify-rom-builds.sh "$(POKEEMERALD_DIR)" "$(POKEEMERALD_TCC_DIR)" "build/baseline-rom.json"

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

# Builds and smoke-tests TinyCC's existing ARM-state cross backend.
# This is deliberately separate from 'modern': it is not a Thumb compiler.
tcc-arm: tcc
	sh ./scripts/build-tcc-arm.sh "$(TCC_DIR)"

# Runs ABI/object conformance probes against an explicitly selected GBA TCC.
# Set TCC_GBA_CC to the compiler under development; this does not imply support.
tcc-gba-check: tcc-source
	sh ./tests/tcc-gba/run.sh

test:
	python3 -m unittest discover -s tests -v

modern: setup
	sh ./scripts/verify-rom-builds.sh "$(POKEEMERALD_DIR)" "$(POKEEMERALD_TCC_DIR)" "build/baseline-rom.json"

clean:
	rm -rf build
