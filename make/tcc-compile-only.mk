# Experimental C-only compile path for Emerald.
# This file is parsed after the upstream Makefile. A static pattern rule is
# used so these explicit object rules take precedence over upstream GCC cc1.
# TCC performs preprocessing, code generation, integrated assembly, and ELF
# object emission. Output is ARM-state until Thumb-1 support is implemented.
TCC ?= ../../build/tcc-arm/bin/tcc
TCC_EMERALD_CPPFLAGS ?= -I include -I tools/agbcc/include -DMODERN=1
TCC_EMERALD_CFLAGS ?= -O0

.PHONY: tcc-objects
tcc-objects: $(C_OBJS)

$(C_OBJS): $(C_BUILDDIR)/%.o: $(C_SUBDIR)/%.c
	@mkdir -p $(dir $@)
	@echo "TCC $<"
	@$(TCC) -E $(TCC_EMERALD_CPPFLAGS) $< | $(PREPROC) -i -g $(ASSETS_DIR_NAME) $< charmap.txt > $(@:.o=.i)
	@$(TCC) $(TCC_EMERALD_CFLAGS) -c -o $@ $(@:.o=.i)
