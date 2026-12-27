SHELL := /bin/sh

POKEEMERALD_URL ?= https://github.com/pret/pokeemerald.git
TCC_URL ?= https://github.com/TinyCC/tinycc.git
POKEEMERALD_DIR := vendor/pokeemerald
TCC_DIR := vendor/tcc
TCC_PREFIX := $(CURDIR)/build/tcc-host

.PHONY: all setup pokeemerald tcc-source tcc tcc-arm modern clean

all: modern

setup: pokeemerald tcc-source

pokeemerald:
	@if [ ! -d "$(POKEEMERALD_DIR)/.git" ]; then \
		mkdir -p vendor; \
		git clone --depth 1 "$(POKEEMERALD_URL)" "$(POKEEMERALD_DIR)"; \
	else \
		echo "pokeemerald checkout already exists"; \
	fi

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

modern: setup tcc
	sh ./scripts/build-modern.sh "$(POKEEMERALD_DIR)" "$(TCC_PREFIX)/bin/tcc"

clean:
	rm -rf build
