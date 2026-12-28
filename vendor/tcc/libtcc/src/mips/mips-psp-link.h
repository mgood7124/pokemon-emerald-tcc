#ifndef TCC_MIPS_PSP_LINK_H
#define TCC_MIPS_PSP_LINK_H

#include "mips-elf32.h"
#include "mips-psp-elf.h"

typedef int (*TCCMipsPspResolveSymbol)(void *opaque, const char *name,
                                       uint32_t *address);

typedef struct {
    uint32_t load_address;
    uint32_t entry_offset;
    TCCMipsPspResolveSymbol resolve_symbol;
    void *resolve_opaque;
} TCCMipsPspLinkConfig;

/*
 * Link one .text-only MIPS ET_REL input model into a PSP ELF32 executable.
 * Defined .text symbols are rebased at load_address. Undefined symbols must
 * be supplied by resolve_symbol. HI16 relocations are paired with the next
 * LO16 relocation for the same symbol. This is deliberately a small first
 * linker subset, not a general ELF object reader or PRX linker.
 */
int tcc_mips_psp_link_text(const uint8_t *text, size_t text_size,
                           const TCCMipsElf32Symbol *symbols,
                           size_t symbol_count,
                           const TCCMipsElf32Relocation *relocations,
                           size_t relocation_count,
                           const TCCMipsPspLinkConfig *config,
                           uint8_t *output, size_t capacity,
                           size_t *written);

#endif
