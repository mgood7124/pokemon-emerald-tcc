#include "mips-psp-elf.h"
#include <string.h>

#define ELF_HEADER_SIZE 52u
#define ELF_PROGRAM_SIZE 32u
#define ELF_LOAD_OFFSET 0x1000u
#define ELF_ALIGN 0x1000u
#define ET_EXEC 2u
#define EM_MIPS 8u
#define PT_LOAD 1u
#define PF_R 4u
#define PF_X 1u

static void put16(uint8_t *p, uint16_t v)
{
    p[0] = (uint8_t)v; p[1] = (uint8_t)(v >> 8);
}
static void put32(uint8_t *p, uint32_t v)
{
    p[0] = (uint8_t)v; p[1] = (uint8_t)(v >> 8);
    p[2] = (uint8_t)(v >> 16); p[3] = (uint8_t)(v >> 24);
}

int tcc_mips_psp_elf32_write(const uint8_t *text, size_t text_size,
                             const TCCMipsPspElf32Config *config,
                             uint8_t *output, size_t capacity,
                             size_t *written)
{
    size_t total;
    uint32_t entry;
    uint8_t *ph;
    if (written == NULL || config == NULL || text == NULL || text_size == 0)
        return TCC_MIPS_PSP_ELF_INVALID;
    *written = 0;
    if ((config->load_address & (ELF_ALIGN - 1u)) != 0 ||
        config->entry_offset >= text_size ||
        (config->entry_offset & 3u) != 0 ||
        (text_size & 3u) != 0 ||
        text_size > UINT32_MAX || text_size > SIZE_MAX - ELF_LOAD_OFFSET ||
        config->load_address > UINT32_MAX - config->entry_offset ||
        config->load_address > UINT32_MAX - (uint32_t)text_size)
        return TCC_MIPS_PSP_ELF_INVALID;
    entry = config->load_address + config->entry_offset;
    total = ELF_LOAD_OFFSET + text_size;
    *written = total;
    if (output == NULL || capacity < total)
        return TCC_MIPS_PSP_ELF_BUFFER_TOO_SMALL;

    memset(output, 0, total);
    output[0] = 0x7f; output[1] = 'E'; output[2] = 'L'; output[3] = 'F';
    output[4] = 1; /* ELFCLASS32 */
    output[5] = 1; /* ELFDATA2LSB */
    output[6] = 1; /* EV_CURRENT */
    put16(output + 16, ET_EXEC);
    put16(output + 18, EM_MIPS);
    put32(output + 20, 1);
    put32(output + 24, entry);
    put32(output + 28, ELF_HEADER_SIZE);
    put32(output + 36, config->machine_flags);
    put16(output + 40, ELF_HEADER_SIZE);
    put16(output + 42, ELF_PROGRAM_SIZE);
    put16(output + 44, 1);

    ph = output + ELF_HEADER_SIZE;
    put32(ph + 0, PT_LOAD);
    put32(ph + 4, ELF_LOAD_OFFSET);
    put32(ph + 8, config->load_address);
    put32(ph + 12, config->load_address);
    put32(ph + 16, (uint32_t)text_size);
    put32(ph + 20, (uint32_t)text_size);
    put32(ph + 24, PF_R | PF_X);
    put32(ph + 28, ELF_ALIGN);
    memcpy(output + ELF_LOAD_OFFSET, text, text_size);
    return TCC_MIPS_PSP_ELF_OK;
}
