# Experimental full-object build path for Emerald.
# Loaded after the upstream Makefile: override every C object recipe so TCC
# performs preprocessing, C code generation, integrated assembly, and ELF
# object emission. Keep upstream rules for hand-written assembly and generated
# data/audio objects. Those rules are required for a complete ROM link.
# NOTE: C output is currently ARM-state, not the Thumb-1 ABI required by Emerald.
TCC ?= ../../build/tcc-arm/bin/tcc
TCC_EMERALD_CPPFLAGS ?= $(CPPFLAGS) -I tools/agbcc/include
TCC_EMERALD_CFLAGS ?= -std=gnu89 -O0

.PHONY: tcc-objects tcc-objects-clean
.DELETE_ON_ERROR:

# OBJS is the upstream Makefile's complete object graph: C, C-embedded asm,
# hand-written asm, generated data asm, and MIDI. Retain C_OBJS as a fallback
# for the isolated rule test and small external fixtures.
TCC_EMERALD_OBJECTS ?= $(if $(strip $(OBJS)),$(OBJS),$(C_OBJS))
tcc-objects: $(TCC_EMERALD_OBJECTS)

# Run every stage separately: a pipeline would hide an earlier failure under
# POSIX sh. Publish .i and .o only after their respective stages succeed.
# Per-target temporary names keep parallel object builds independent.
$(C_OBJS): $(C_BUILDDIR)/%.o: $(C_SUBDIR)/%.c
	@set -eu; \
	mkdir -p "$(dir $@)"; \
	tmp="$@.tmp.$$$$"; pre="$$tmp.pre"; intermediate="$$tmp.i"; \
	trap 'rm -f "$$tmp" "$$pre" "$$intermediate"' EXIT HUP INT TERM; \
	echo "TCC $<"; \
	$(TCC) -E $(TCC_EMERALD_CPPFLAGS) "$<" > "$$pre"; \
	$(PREPROC) -i -g $(ASSETS_DIR_NAME) "$<" charmap.txt < "$$pre" > "$$intermediate"; \
	$(TCC) $(TCC_EMERALD_CFLAGS) -c -o "$$tmp" "$$intermediate"; \
	mv "$$intermediate" "$(@:.o=.i)"; \
	mv "$$tmp" "$@"; \
	rm -f "$$pre"

tcc-objects-clean:
	rm -f $(C_OBJS) $(C_OBJS:.o=.i)
