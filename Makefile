SHELL := /bin/sh

POKEEMERALD_URL ?= https://github.com/pret/pokeemerald.git
TCC_URL ?= https://github.com/TinyCC/tinycc.git
POKEEMERALD_DIR := vendor/pokeemerald
POKEEMERALD_TCC_DIR := work/pokeemerald-tcc
TCC_DIR := vendor/tcc
TCC_PREFIX := $(CURDIR)/build/tcc-host
TCC_GBA_PREFIX := $(CURDIR)/build/tcc-gba

.PHONY: all setup pokeemerald prepare-pokeemerald emerald-copy baseline-rom verify-rom tcc-source tcc tcc-arm tcc-gba-check test modern clean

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
