# Experimental C-only compile path for Emerald.
# Loaded after the upstream Makefile: this static pattern rule overrides its
# GCC cc1 -> GNU as recipe for every C object without changing assembly rules.
# TCC performs preprocessing, C code generation, integrated assembly, and ELF
# object emission. ARM-state output is temporary until Thumb-1 is implemented.
TCC ?= ../../build/tcc-arm/bin/tcc
TCC_EMERALD_CPPFLAGS ?= $(CPPFLAGS) -I tools/agbcc/include
TCC_EMERALD_CFLAGS ?= -std=gnu89 -O0

.PHONY: tcc-objects tcc-objects-clean
tcc-objects: $(C_OBJS)

# Keep the normal object paths so Make's incremental timestamp checks work.
# Keep intermediate .i files for fast diagnosis; remove with clean target.
$(C_OBJS): $(C_BUILDDIR)/%.o: $(C_SUBDIR)/%.c
	@mkdir -p $(dir $@)
	@echo "TCC $<"
	@$(TCC) -E $(TCC_EMERALD_CPPFLAGS) $< | $(PREPROC) -i -g $(ASSETS_DIR_NAME) $< charmap.txt > $(@:.o=.i)
	@$(TCC) $(TCC_EMERALD_CFLAGS) -c -o $@ $(@:.o=.i)

tcc-objects-clean:
	rm -f $(C_OBJS) $(C_OBJS:.o=.i)
