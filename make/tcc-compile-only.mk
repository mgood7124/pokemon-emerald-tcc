# Experimental C-only compile path for Emerald.
# Loaded after the upstream Makefile: this static pattern rule overrides its
# GCC cc1 -> GNU as recipe for every C object without changing assembly rules.
# TCC performs preprocessing, C code generation, integrated assembly, and ELF
# object emission. ARM-state output is temporary until Thumb-1 is implemented.
TCC ?= ../../build/tcc-arm/bin/tcc
TCC_EMERALD_CPPFLAGS ?= $(CPPFLAGS) -I tools/agbcc/include
TCC_EMERALD_CFLAGS ?= -std=gnu89 -O0

.PHONY: tcc-objects tcc-objects-clean
.DELETE_ON_ERROR:

tcc-objects: $(C_OBJS)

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
