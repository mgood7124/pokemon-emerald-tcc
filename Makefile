SHELL := /bin/sh

# Source is expected to be committed directly into this repository.
POKEEMERALD_DIR := pokeemerald
POKEEMERALD_TCC_DIR := work/pokeemerald-tcc
TCC_DIR := vendor/tcc
TCC_PIN := 8c2bf2a85174cdc7360a9ba799821f4e617f09b4
TCC_BOOTSTRAP_PREFIX := $(CURDIR)/build/tcc-bootstrap
TCC_BOOTSTRAP_BUILD := $(CURDIR)/build/tcc-bootstrap-cmake
BOOTSTRAP_CC ?= $(shell command -v clang 2>/dev/null || command -v gcc 2>/dev/null || command -v cc 2>/dev/null)
TCC_GBA_BIN ?= $(TCC_BOOTSTRAP_PREFIX)/bin/tcc
MGBA_URL ?= https://github.com/mgba-emu/mgba.git
MGBA_DIR := vendor/mgba
MGBA_BUILD := $(CURDIR)/build/mgba
PSPSDK_ROOT ?= $(if $(PSPDEV),$(PSPDEV)/psp/sdk,)
PSP_OUTPUT_KIND ?= elf

.PHONY: arm-thumb-reloc-test arm-thumb-mode-test all optimized clang-optimized thumb1-test thumb1-cmake-test thumb1-codegen-test tcc-thumb1-backend setup tcc-emerald-objects tcc-gba-smoke tcc-psp-backend psp-sdk-source psp-sdk-check psp-sdk-flags pokeemerald agbcc prepare-pokeemerald emerald-copy baseline-rom verify-rom clang-baseline tcc-modern tcc-source tcc-bootstrap tcc tcc-arm tcc-gba-check tcc-production-audit test mgba-source mgba run-mgba modern clean

# Default build uses TCC for Emerald C translation units. This is the fastest
# useful build until the Thumb-1 backend and native GBA ROM linker are ready.
# The source tree must already exist in pokeemerald/ and its working copy in
# work/pokeemerald-tcc/ (created explicitly with `make emerald-copy`).
all: tcc-emerald-objects

# Validate checked-in sources only. These targets never clone or fetch.
setup: pokeemerald tcc-source tcc-bootstrap

pokeemerald:
	@test -f "$(POKEEMERALD_DIR)/Makefile" || { echo "Missing checked-in pokeemerald source at $(POKEEMERALD_DIR). Add the reviewed upstream source tree; setup never clones it." >&2; exit 2; }

tcc-source:
	@test -f "$(TCC_DIR)/CMakeLists.txt" || { echo "Missing checked-in TinyCC source at $(TCC_DIR). Import the pinned source tree; setup never clones it." >&2; exit 2; }
	@test -f "$(TCC_DIR)/UPSTREAM-REVISION" || { echo "Missing $(TCC_DIR)/UPSTREAM-REVISION; source provenance must be recorded." >&2; exit 2; }
	@grep -q "$(TCC_PIN)" "$(TCC_DIR)/UPSTREAM-REVISION" || { echo "TinyCC source does not match pinned revision $(TCC_PIN)." >&2; exit 2; }

prepare-pokeemerald: emerald-copy
	python3 ./scripts/prepare-pokeemerald.py "$(POKEEMERALD_TCC_DIR)/Makefile"

emerald-copy: pokeemerald
	python3 ./scripts/copy-emerald.py "$(POKEEMERALD_DIR)" "$(POKEEMERALD_TCC_DIR)"

# The original pret checksum belongs to an unmodified checkout and legacy AGBCC.
agbcc: pokeemerald
	POKEEMERALD_DIR="$(CURDIR)/$(POKEEMERALD_DIR)" AGBCC_DIR="$(CURDIR)/vendor/agbcc" sh ./scripts/build-agbcc-termux.sh

baseline-rom: agbcc
	cd "$(POKEEMERALD_DIR)" && make compare

clang-baseline:
	sh ./scripts/preserve-clang-modern-baseline.sh build/clang-baseline

# Fail closed until the complete GBA target is implemented in TCC.
tcc-modern: tcc-arm
	@echo "TCC ARM-state driver is built, but Emerald requires Thumb-1 and its matching ABI." >&2
	@echo "GBA runtime, full Thumb assembler, linker layout, and direct ROM generation are not yet implemented." >&2
	@echo "No external compiler, assembler, linker, or ROM builder will be substituted." >&2
	@exit 2

verify-rom: baseline-rom


# Fast iteration: compile only Emerald C translation units with TCC.
# Keep the working tree independent: never recreate/overwrite it as a build
# prerequisite, since it may contain user modifications.
tcc-emerald-objects: tcc-arm
	TCC_GBA_BIN="$(CURDIR)/build/tcc-arm/bin/tcc" sh ./scripts/compile-emerald-tcc.sh "$(CURDIR)/$(POKEEMERALD_TCC_DIR)"

# Recompile all C units with TinyCC's available low-cost optimization level.
# TCC is intentionally kept fast; this is not a GCC/Clang-style optimizing
# pipeline and does not enable expensive whole-program/LTO passes.
# Comparison build: use the upstream modern build with Clang and its ARM7TDMI
# Thumb code-generation flags. This is a comparison path, never a TCC fallback.
clang-optimized:
	@test -f "$(POKEEMERALD_TCC_DIR)/Makefile" || { echo "Missing Emerald working tree: run make emerald-copy first." >&2; exit 2; }
	command -v clang >/dev/null 2>&1 || { echo "clang is required for clang-optimized." >&2; exit 2; }
	cd "$(POKEEMERALD_TCC_DIR)" && $(MAKE) MODERN=1 CC=clang CFLAGS="$(CFLAGS) -O2 -mcpu=arm7tdmi -mthumb" -j$(if $(JOBS),$(JOBS),4)

optimized: tcc-arm
	TCC_GBA_BIN="$(CURDIR)/build/tcc-arm/bin/tcc" \
	TCC_EMERALD_CFLAGS="-std=gnu89 -O1" TCC_FORCE_REBUILD=1 \
	sh ./scripts/compile-emerald-tcc.sh "$(CURDIR)/$(POKEEMERALD_TCC_DIR)"

# Fast compiler-only regression: TCC writes the ARM ELF object itself; no GNU as.
tcc-gba-smoke: tcc-arm
	TCC_GBA_CC="$(CURDIR)/build/tcc-arm/bin/tcc" sh ./tests/tcc-gba/tcc-smoke.sh

# Optional emulator source build; not part of setup or production ROM creation.
mgba-source:
	@if [ ! -d "$(MGBA_DIR)/.git" ]; then mkdir -p vendor; git clone --depth 1 "$(MGBA_URL)" "$(MGBA_DIR)"; else echo "mGBA source checkout already exists"; fi

mgba: mgba-source
	cmake -S "$(MGBA_DIR)" -B "$(MGBA_BUILD)" -DBUILD_QT=OFF -DBUILD_SDL=ON -DBUILD_LIBRETRO=OFF -DBUILD_TEST=OFF
	cmake --build "$(MGBA_BUILD)" --parallel

run-mgba: mgba
	sh ./scripts/run-mgba.sh "$(ROM)"

# The host compiler is used only by CMake to build native TCC.
tcc-bootstrap: tcc-source
	BOOTSTRAP_CC="$(BOOTSTRAP_CC)" sh ./scripts/bootstrap-tcc.sh "$(TCC_DIR)" "$(TCC_BOOTSTRAP_PREFIX)" "$(TCC_BOOTSTRAP_BUILD)" "$(BOOTSTRAP_CC)"

# Build the isolated Allegrex encoder/ABI/ELF foundation as a native static
# library. This does not claim that libtcc's C compiler can target MIPS yet.
tcc-psp-backend: tcc-source
	cmake -S "$(TCC_DIR)" -B "$(CURDIR)/build/tcc-psp-backend-cmake" \
		-DCMAKE_C_COMPILER="$(BOOTSTRAP_CC)" \
		-DCMAKE_BUILD_TYPE=Release \
		-DTCC_TARGET=X86_64 \
		-DTCC_BUILD_MIPS_PSP_BACKEND=ON
	cmake --build "$(CURDIR)/build/tcc-psp-backend-cmake" --target tcc-mips-psp-backend --parallel

tcc: tcc-bootstrap

tcc-arm: tcc-source
	BOOTSTRAP_CC="$(BOOTSTRAP_CC)" sh ./scripts/build-tcc-arm.sh "$(TCC_DIR)" "$(CURDIR)/build/tcc-arm" "$(CURDIR)/build/tcc-arm-cmake" "$(BOOTSTRAP_CC)"

thumb1-test:
	sh ./tests/test-thumb1-encode.sh

thumb1-codegen-test: tcc-source
	mkdir -p build
	$(BOOTSTRAP_CC) -std=c99 -Wall -Wextra -Werror \
		$(TCC_DIR)/libtcc/src/thumb1-encode.c \
		$(TCC_DIR)/libtcc/src/thumb1-codegen.c \
		tests/test-thumb1-codegen.c -o build/thumb1-codegen-test
	./build/thumb1-codegen-test

# Exercise the same encoder suite through the vendored project's CTest setup.
thumb1-cmake-test: tcc-source
	cmake -S "$(TCC_DIR)" -B "$(CURDIR)/build/thumb1-cmake-test" \
		-DCMAKE_C_COMPILER="$(BOOTSTRAP_CC)" \
		-DCMAKE_BUILD_TYPE=Release -DTCC_TARGET=X86_64 \
		-DBUILD_TESTING=ON
	cmake --build "$(CURDIR)/build/thumb1-cmake-test" --target test-thumb1-encode test-thumb1-codegen --parallel
	ctest --test-dir "$(CURDIR)/build/thumb1-cmake-test" --output-on-failure -R '^thumb1-(encode|codegen)$'
arm-thumb-reloc-test:
	mkdir -p build
	$(BOOTSTRAP_CC) -std=c99 -Wall -Wextra -Werror tests/test-arm-thumb-reloc.c -o build/arm-thumb-reloc-test
	./build/arm-thumb-reloc-test

arm-thumb-mode-test: tcc-arm
	sh ./tests/test-arm-thumb-mode.sh "$(CURDIR)/build/tcc-arm/bin/tcc"

# Build the checked Thumb-1 instruction encoder alongside the ARM TCC build.
tcc-thumb1-backend: tcc-arm
	cmake --build "$(CURDIR)/build/tcc-arm-cmake" --target tcc-thumb1-encoder --parallel

tcc-gba-check: tcc-source
	sh ./tests/tcc-gba/run.sh

# PSP support is a separate MIPS/Allegrex target; never reuse the GBA ARM backend.
psp-sdk-source:
	@test -f vendor/pspsdk/PSPSDK-REVISION || { echo "PSPSDK source provenance missing." >&2; exit 2; }

psp-sdk-check:
	@PSPSDK_ROOT="$(PSPSDK_ROOT)" PSP_OUTPUT_KIND="$(PSP_OUTPUT_KIND)" sh ./scripts/psp-sdk-config.sh >/dev/null

psp-sdk-flags:
	@PSPSDK_ROOT="$(PSPSDK_ROOT)" PSP_OUTPUT_KIND="$(PSP_OUTPUT_KIND)" sh ./scripts/psp-sdk-config.sh

tcc-psp: psp-sdk-check
	@echo "PSPSDK validated. TCC target remains unavailable: integrated MIPS Allegrex code generation and PSP ABI/linker are incomplete." >&2
	@echo "The PSP target must emit little-endian MIPS ELF (EM_MIPS), then handle PSP PRX relocations internally." >&2
	@echo "No external cross compiler, assembler, linker, or psp-prxgen will be substituted." >&2
	@exit 2

tcc-psp-prx: tcc-psp
	@echo "Unreachable until the native TCC PSP ELF linker and PRX writer are implemented." >&2
	@exit 2

verify-psp-artifact:
	python3 ./scripts/verify-psp-artifact.py "$(PSP_ARTIFACT)" --kind "$(PSP_ARTIFACT_KIND)"

test: tcc-emerald-build-test thumb1-test thumb1-codegen-test thumb1-cmake-test arm-thumb-reloc-test arm-thumb-mode-test
	python3 -m unittest discover -s tests -v
	sh ./tests/test-mips-encode.sh
	sh ./tests/test-mips-psp-elf.sh
	sh ./tests/test-mips-psp-link.sh

tcc-emerald-build-test:
	sh ./tests/test-tcc-emerald-build.sh

TCC_BUILD_LOG ?= build/tcc-emerald-build.log
tcc-production-audit:
	sh ./scripts/check-tcc-production-deps.sh "$(TCC_BUILD_LOG)"

modern: tcc-modern

clean:
	rm -rf build


# Build the checked Thumb-1 instruction encoder alongside the ARM TCC build.
tcc-thumb1-backend: tcc-arm
	cmake --build "$(CURDIR)/build/tcc-arm-cmake" --target tcc-thumb1-encoder --parallel

tcc-gba-check: tcc-source
	sh ./tests/tcc-gba/run.sh

# PSP support is a separate MIPS/Allegrex target; never reuse the GBA ARM backend.
psp-sdk-source:
	@test -f vendor/pspsdk/PSPSDK-REVISION || { echo "PSPSDK source provenance missing." >&2; exit 2; }

psp-sdk-check:
	@PSPSDK_ROOT="$(PSPSDK_ROOT)" PSP_OUTPUT_KIND="$(PSP_OUTPUT_KIND)" sh ./scripts/psp-sdk-config.sh >/dev/null

psp-sdk-flags:
	@PSPSDK_ROOT="$(PSPSDK_ROOT)" PSP_OUTPUT_KIND="$(PSP_OUTPUT_KIND)" sh ./scripts/psp-sdk-config.sh

tcc-psp: psp-sdk-check
	@echo "PSPSDK validated. TCC target remains unavailable: integrated MIPS Allegrex code generation and PSP ABI/linker are incomplete." >&2
	@echo "The PSP target must emit little-endian MIPS ELF (EM_MIPS), then handle PSP PRX relocations internally." >&2
	@echo "No external cross compiler, assembler, linker, or psp-prxgen will be substituted." >&2
	@exit 2

tcc-psp-prx: tcc-psp
	@echo "Unreachable until the native TCC PSP ELF linker and PRX writer are implemented." >&2
	@exit 2

verify-psp-artifact:
	python3 ./scripts/verify-psp-artifact.py "$(PSP_ARTIFACT)" --kind "$(PSP_ARTIFACT_KIND)"

test: thumb1-test thumb1-codegen-test thumb1-cmake-test
	python3 -m unittest discover -s tests -v
	sh ./tests/test-mips-encode.sh
	sh ./tests/test-mips-psp-elf.sh
	sh ./tests/test-mips-psp-link.sh

TCC_BUILD_LOG ?= build/tcc-emerald-build.log
tcc-production-audit:
	sh ./scripts/check-tcc-production-deps.sh "$(TCC_BUILD_LOG)"

modern: tcc-modern

clean:
	rm -rf build


# Build the checked Thumb-1 instruction encoder alongside the ARM TCC build.
tcc-thumb1-backend: tcc-arm
	cmake --build "$(CURDIR)/build/tcc-arm-cmake" --target tcc-thumb1-encoder --parallel

tcc-gba-check: tcc-source
	sh ./tests/tcc-gba/run.sh

# PSP support is a separate MIPS/Allegrex target; never reuse the GBA ARM backend.
psp-sdk-source:
	@test -f vendor/pspsdk/PSPSDK-REVISION || { echo "PSPSDK source provenance missing." >&2; exit 2; }

psp-sdk-check:
	@PSPSDK_ROOT="$(PSPSDK_ROOT)" PSP_OUTPUT_KIND="$(PSP_OUTPUT_KIND)" sh ./scripts/psp-sdk-config.sh >/dev/null

psp-sdk-flags:
	@PSPSDK_ROOT="$(PSPSDK_ROOT)" PSP_OUTPUT_KIND="$(PSP_OUTPUT_KIND)" sh ./scripts/psp-sdk-config.sh

tcc-psp: psp-sdk-check
	@echo "PSPSDK validated. TCC target remains unavailable: integrated MIPS Allegrex code generation and PSP ABI/linker are incomplete." >&2
	@echo "The PSP target must emit little-endian MIPS ELF (EM_MIPS), then handle PSP PRX relocations internally." >&2
	@echo "No external cross compiler, assembler, linker, or psp-prxgen will be substituted." >&2
	@exit 2

tcc-psp-prx: tcc-psp
	@echo "Unreachable until the native TCC PSP ELF linker and PRX writer are implemented." >&2
	@exit 2

verify-psp-artifact:
	python3 ./scripts/verify-psp-artifact.py "$(PSP_ARTIFACT)" --kind "$(PSP_ARTIFACT_KIND)"

test: thumb1-test thumb1-codegen-test thumb1-cmake-test
	python3 -m unittest discover -s tests -v
	sh ./tests/test-mips-encode.sh
	sh ./tests/test-mips-psp-elf.sh
	sh ./tests/test-mips-psp-link.sh

TCC_BUILD_LOG ?= build/tcc-emerald-build.log
tcc-production-audit:
	sh ./scripts/check-tcc-production-deps.sh "$(TCC_BUILD_LOG)"

modern: tcc-modern

clean:
	rm -rf build


# Build the checked Thumb-1 instruction encoder alongside the ARM TCC build.
tcc-thumb1-backend: tcc-arm
	cmake --build "$(CURDIR)/build/tcc-arm-cmake" --target tcc-thumb1-encoder --parallel

tcc-gba-check: tcc-source
	sh ./tests/tcc-gba/run.sh

# PSP support is a separate MIPS/Allegrex target; never reuse the GBA ARM backend.
psp-sdk-source:
	@test -f vendor/pspsdk/PSPSDK-REVISION || { echo "PSPSDK source provenance missing." >&2; exit 2; }

psp-sdk-check:
	@PSPSDK_ROOT="$(PSPSDK_ROOT)" PSP_OUTPUT_KIND="$(PSP_OUTPUT_KIND)" sh ./scripts/psp-sdk-config.sh >/dev/null

psp-sdk-flags:
	@PSPSDK_ROOT="$(PSPSDK_ROOT)" PSP_OUTPUT_KIND="$(PSP_OUTPUT_KIND)" sh ./scripts/psp-sdk-config.sh

tcc-psp: psp-sdk-check
	@echo "PSPSDK validated. TCC target remains unavailable: integrated MIPS Allegrex code generation and PSP ABI/linker are incomplete." >&2
	@echo "The PSP target must emit little-endian MIPS ELF (EM_MIPS), then handle PSP PRX relocations internally." >&2
	@echo "No external cross compiler, assembler, linker, or psp-prxgen will be substituted." >&2
	@exit 2

tcc-psp-prx: tcc-psp
	@echo "Unreachable until the native TCC PSP ELF linker and PRX writer are implemented." >&2
	@exit 2

verify-psp-artifact:
	python3 ./scripts/verify-psp-artifact.py "$(PSP_ARTIFACT)" --kind "$(PSP_ARTIFACT_KIND)"

test: thumb1-test thumb1-codegen-test thumb1-cmake-test
	python3 -m unittest discover -s tests -v
	sh ./tests/test-mips-encode.sh
	sh ./tests/test-mips-psp-elf.sh
	sh ./tests/test-mips-psp-link.sh

TCC_BUILD_LOG ?= build/tcc-emerald-build.log
tcc-production-audit:
	sh ./scripts/check-tcc-production-deps.sh "$(TCC_BUILD_LOG)"

modern: tcc-modern

clean:
	rm -rf build
