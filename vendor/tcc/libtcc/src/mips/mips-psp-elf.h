#ifndef TCC_MIPS_PSP_ELF_H
#define TCC_MIPS_PSP_ELF_H
#include <stddef.h>
#include <stdint.h>

enum {
    TCC_MIPS_PSP_ELF_OK = 0,
    TCC_MIPS_PSP_ELF_INVALID = -1,
    TCC_MIPS_PSP_ELF_OVERFLOW = -2,
    TCC_MIPS_PSP_ELF_BUFFER_TOO_SMALL = -3
};

typedef struct {
    uint32_t load_address; /* Must be 4 KiB aligned. */
    uint32_t entry_offset; /* Byte offset within text. */
    uint32_t machine_flags; /* ELF e_flags; supplied by target configuration. */
} TCCMipsPspElf32Config;

/*
 * Emit a minimal little-endian MIPS32 ET_EXEC image with one RX PT_LOAD.
 * The segment starts at file offset 0x1000 and at load_address. This is a
 * bootstrap image layout only: no data/BSS, runtime startup, imports, or PRX
 * module metadata are synthesized here.
 *
 * output=NULL/capacity=0 is a size query. BUFFER_TOO_SMALL reports required
 * bytes through written.
 */
int tcc_mips_psp_elf32_write(const uint8_t *text, size_t text_size,
                             const TCCMipsPspElf32Config *config,
                             uint8_t *output, size_t capacity,
                             size_t *written);
#endif
