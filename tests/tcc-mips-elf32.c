#include <assert.h>
#include <stdint.h>
#include <stdlib.h>
#include <string.h>
#include "mips-elf32.h"

static uint16_t get16(const uint8_t *p)
{
    return (uint16_t)(p[0] | ((uint16_t)p[1] << 8));
}

static uint32_t get32(const uint8_t *p)
{
    return (uint32_t)p[0] | ((uint32_t)p[1] << 8) |
           ((uint32_t)p[2] << 16) | ((uint32_t)p[3] << 24);
}

int main(void)
{
    static const uint8_t text[] = {0x21,0x10,0x85,0x00,0x00,0x00,0x00,0x0c};
    static const TCCMipsElf32Symbol symbols[] = {
        {"callee", 0, 8, 0x12, 0, TCC_MIPS_ELF32_SHN_TEXT},
        {"external", 0, 0, 0x10, 0, TCC_MIPS_ELF32_SHN_UNDEF}
    };
    static const TCCMipsElf32Relocation relocs[] = {
        {0, 0, 4}, {4, 1, 2}
    };
    size_t size = 0;
    uint8_t *elf;
    uint32_t shoff, symoff, reloff;

    assert(tcc_mips_elf32_write(text, sizeof(text), symbols, 2, relocs, 2,
                                NULL, 0, &size) == TCC_MIPS_ELF32_BUFFER_TOO_SMALL);
    assert(size > 52);
    elf = (uint8_t *)malloc(size);
    assert(elf != NULL);
    assert(tcc_mips_elf32_write(text, sizeof(text), symbols, 2, relocs, 2,
                                elf, size, &size) == TCC_MIPS_ELF32_OK);
    assert(memcmp(elf, "\177ELF", 4) == 0);
    assert(elf[4] == 1 && elf[5] == 1);
    assert(get16(elf + 16) == 1 && get16(elf + 18) == 8);
    assert(get16(elf + 48) == 6 && get16(elf + 50) == 5);
    shoff = get32(elf + 32);
    assert(shoff + 6u * 40u == size);
    assert(get32(elf + shoff + 40 + 4) == 1); /* .text type */
    assert(get32(elf + shoff + 80 + 4) == 9); /* .rel.text type */
    assert(get32(elf + shoff + 80 + 24) == 3); /* link -> symtab */
    assert(get32(elf + shoff + 80 + 28) == 1); /* info -> .text */
    reloff = get32(elf + shoff + 80 + 16);
    assert(get32(elf + reloff) == 0);
    assert(get32(elf + reloff + 4) == ((2u << 8) | 4u));
    assert(get32(elf + reloff + 12) == ((3u << 8) | 2u));
    symoff = get32(elf + shoff + 120 + 16);
    assert(get16(elf + symoff + 16 + 14) == 1);
    assert(elf[symoff + 2u * 16u + 12] == 0x12);
    assert(get16(elf + shoff + 120 + 28) == 2); /* first global symbol */
    assert(tcc_mips_elf32_write(text, sizeof(text), symbols, 2, relocs, 2,
                                elf, size - 1, &size) ==
           TCC_MIPS_ELF32_BUFFER_TOO_SMALL);
    assert(tcc_mips_elf32_write(text, sizeof(text), symbols, 2, relocs, 2,
                                elf, size, &size) == TCC_MIPS_ELF32_OK);
    {
        TCCMipsElf32Relocation bad = {6, 0, 4};
        assert(tcc_mips_elf32_write(text, sizeof(text), symbols, 2, &bad, 1,
                                    elf, size, &size) == TCC_MIPS_ELF32_INVALID);
    }
    {
        TCCMipsElf32Relocation bad = {0, 2, 4};
        assert(tcc_mips_elf32_write(text, sizeof(text), symbols, 2, &bad, 1,
                                    elf, size, &size) == TCC_MIPS_ELF32_INVALID);
    }
    free(elf);
    return 0;
}
