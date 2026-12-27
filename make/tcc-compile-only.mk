# Experimental C-only compile path for Emerald.
# Invoke after the upstream Makefile so this later pattern rule replaces its
# GCC cc1 -> GNU as pipeline. TCC performs preprocessing, code generation,
# integrated assembly, and ELF object emission. This deliberately builds
# ARM-state objects until Thumb-1 support is implemented.
TCC ?= ../../build/tcc-arm/bin/tcc
TCC_EMERALD_CPPFLAGS ?= -I include -I tools/agbcc/include -DMODERN=1
TCC_EMERALD_CFLAGS ?= -O0

.PHONY: tcc-objects
tcc-objects: $(C_OBJS)

$(C_BUILDDIR)/%.o: $(C_SUBDIR)/%.c
	@mkdir -p $(dir $@)
	@echo "TCC $<"
	@$(TCC) -E $(TCC_EMERALD_CPPFLAGS) $< | $(PREPROC) -i -g $(ASSETS_DIR_NAME) $< charmap.txt > $(@:.o=.i)
	@$(TCC) $(TCC_EMERALD_CFLAGS) -c -o $@ $(@:.o=.i)
