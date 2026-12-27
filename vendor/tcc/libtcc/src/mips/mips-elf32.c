#include "mips-elf32.h"

#include <limits.h>
#include <string.h>

#define ELF_HEADER_SIZE 52u
#define ELF_SECTION_SIZE 40u
#define ELF_SYMBOL_SIZE 16u
#define ELF_REL_SIZE 8u
#define SHF_ALLOC 0x2u
#define SHF_EXECINSTR 0x4u
#define SHT_PROGBITS 1u
#define SHT_SYMTAB 2u
#define SHT_STRTAB 3u
#define SHT_REL 9u
#define EM_MIPS 8u
#define ET_REL 1u
#define EV_CURRENT 1u

static int add_size(size_t *value, size_t amount)
{
    if (amount > SIZE_MAX - *value)
        return 0;
    *value += amount;
    return 1;
}

static int align_size(size_t *value, size_t alignment)
{
    size_t remainder = *value % alignment;
    return remainder == 0 || add_size(value, alignment - remainder);
}

static void put16(uint8_t *p, uint16_t v)
{
    p[0] = (uint8_t)v;
    p[1] = (uint8_t)(v >> 8);
}

static void put32(uint8_t *p, uint32_t v)
{
    p[0] = (uint8_t)v;
    p[1] = (uint8_t)(v >> 8);
    p[2] = (uint8_t)(v >> 16);
    p[3] = (uint8_t)(v >> 24);
}

static int valid_name(const char *name)
{
    return name != NULL && name[0] != '\0';
}

static int valid_relocation_type(uint8_t type)
{
    return type == 2u || type == 4u || type == 5u ||
           type == 6u || type == 10u;
}

static void write_section(uint8_t *p, uint32_t name, uint32_t type,
                          uint32_t flags, uint32_t offset, uint32_t size,
                          uint32_t link, uint32_t info, uint32_t alignment,
                          uint32_t entry_size)
{
    put32(p + 0, name);
    put32(p + 4, type);
    put32(p + 8, flags);
    put32(p + 12, 0);
    put32(p + 16, offset);
    put32(p + 20, size);
    put32(p + 24, link);
    put32(p + 28, info);
    put32(p + 32, alignment);
    put32(p + 36, entry_size);
}

int tcc_mips_elf32_write(const uint8_t *text, size_t text_size,
                         const TCCMipsElf32Symbol *symbols, size_t symbol_count,
                         const TCCMipsElf32Relocation *relocations,
                         size_t relocation_count,
                         uint8_t *output, size_t capacity, size_t *written)
{
    static const char section_names[] =
        "\0.text\0.rel.text\0.symtab\0.strtab\0.shstrtab\0";
    static const uint32_t section_name_offsets[6] = {0, 1, 7, 17, 25, 33};
    size_t strtab_size = 1, total, text_off, rel_off, sym_off, str_off;
    size_t shstr_off, shoff, i, sym_count, rel_bytes;
    uint8_t *p;
    int result = TCC_MIPS_ELF32_INVALID;

    if (written == NULL || (text_size != 0 && text == NULL) ||
        (symbol_count != 0 && symbols == NULL) ||
        (relocation_count != 0 && relocations == NULL))
        return TCC_MIPS_ELF32_INVALID;
    *written = 0;
    if (symbol_count > (size_t)0x00fffffeu ||
        symbol_count > (SIZE_MAX / sizeof(uint32_t)) - 1u ||
        relocation_count > SIZE_MAX / ELF_REL_SIZE ||
        symbol_count > (SIZE_MAX / ELF_SYMBOL_SIZE) - 2u)
        return TCC_MIPS_ELF32_OVERFLOW;

    /* Calculate string table size and validate every public symbol. */
    for (i = 0; i < symbol_count; ++i) {
        size_t n;
        unsigned binding;
        if (!valid_name(symbols[i].name))
            return TCC_MIPS_ELF32_INVALID;
        binding = symbols[i].info >> 4;
        if ((binding != TCC_MIPS_ELF32_STB_GLOBAL &&
             binding != TCC_MIPS_ELF32_STB_WEAK) ||
            (symbols[i].section_index != TCC_MIPS_ELF32_SHN_UNDEF &&
             symbols[i].section_index != TCC_MIPS_ELF32_SHN_TEXT) ||
            symbols[i].other != 0)
            return TCC_MIPS_ELF32_INVALID;
        if (symbols[i].section_index == TCC_MIPS_ELF32_SHN_TEXT &&
            (symbols[i].value > text_size ||
             symbols[i].size > text_size - symbols[i].value))
            return TCC_MIPS_ELF32_INVALID;
        n = strlen(symbols[i].name) + 1u;
        if (!add_size(&strtab_size, n))
            return TCC_MIPS_ELF32_OVERFLOW;
    }
    sym_count = symbol_count + 2u;
    if (relocation_count > UINT32_MAX / ELF_REL_SIZE ||
        text_size > UINT32_MAX || strtab_size > UINT32_MAX ||
        sym_count > UINT32_MAX / ELF_SYMBOL_SIZE)
        return TCC_MIPS_ELF32_OVERFLOW;
    rel_bytes = relocation_count * ELF_REL_SIZE;
    for (i = 0; i < relocation_count; ++i) {
        if (!valid_relocation_type(relocations[i].type) ||
            relocations[i].symbol_index >= symbol_count ||
            (relocations[i].offset & 3u) != 0 ||
            relocations[i].offset > text_size ||
            text_size - relocations[i].offset < 4u)
            return TCC_MIPS_ELF32_INVALID;
    }

    total = ELF_HEADER_SIZE;
    if (!align_size(&total, 4u)) return TCC_MIPS_ELF32_OVERFLOW;
    text_off = total;
    if (!add_size(&total, text_size) || !align_size(&total, 4u))
        return TCC_MIPS_ELF32_OVERFLOW;
    rel_off = total;
    if (!add_size(&total, rel_bytes) || !align_size(&total, 4u))
        return TCC_MIPS_ELF32_OVERFLOW;
    sym_off = total;
    if (!add_size(&total, sym_count * ELF_SYMBOL_SIZE) ||
        !align_size(&total, 4u))
        return TCC_MIPS_ELF32_OVERFLOW;
    str_off = total;
    if (!add_size(&total, strtab_size) || !align_size(&total, 4u))
        return TCC_MIPS_ELF32_OVERFLOW;
    shstr_off = total;
    if (!add_size(&total, sizeof(section_names)) || !align_size(&total, 4u))
        return TCC_MIPS_ELF32_OVERFLOW;
    shoff = total;
    if (!add_size(&total, 6u * ELF_SECTION_SIZE) || total > UINT32_MAX)
        return TCC_MIPS_ELF32_OVERFLOW;
    *written = total;
    if (output == NULL || capacity < total)
        return TCC_MIPS_ELF32_BUFFER_TOO_SMALL;

    memset(output, 0, total);
    p = output;
    p[0] = 0x7f; p[1] = 'E'; p[2] = 'L'; p[3] = 'F';
    p[4] = 1; p[5] = 1; p[6] = EV_CURRENT;
    put16(p + 16, ET_REL);
    put16(p + 18, EM_MIPS);
    put32(p + 20, EV_CURRENT);
    put32(p + 32, (uint32_t)shoff);
    put16(p + 40, ELF_HEADER_SIZE);
    put16(p + 46, ELF_SECTION_SIZE);
    put16(p + 48, 6);
    put16(p + 50, 5);

    if (text_size != 0)
        memcpy(p + text_off, text, text_size);
    for (i = 0; i < relocation_count; ++i) {
        uint8_t *r = p + rel_off + i * ELF_REL_SIZE;
        put32(r, relocations[i].offset);
        put32(r + 4, ((relocations[i].symbol_index + 2u) << 8) |
                         relocations[i].type);
    }

    /* Null symbol is zero-filled. The second entry is the local .text symbol. */
    put32(p + sym_off + ELF_SYMBOL_SIZE + 4, 0);
    p[sym_off + ELF_SYMBOL_SIZE + 12] = 3; /* STB_LOCAL | STT_SECTION */
    put16(p + sym_off + ELF_SYMBOL_SIZE + 14, 1);
    {
        size_t cursor = str_off + 1u;
        for (i = 0; i < symbol_count; ++i) {
            size_t n = strlen(symbols[i].name) + 1u;
            uint8_t *s = p + sym_off + (i + 2u) * ELF_SYMBOL_SIZE;
            put32(s, (uint32_t)(cursor - str_off));
            put32(s + 4, symbols[i].value);
            put32(s + 8, symbols[i].size);
            s[12] = symbols[i].info;
            s[13] = symbols[i].other;
            put16(s + 14, symbols[i].section_index);
            memcpy(p + cursor, symbols[i].name, n);
            cursor += n;
        }
    }
    memcpy(p + shstr_off, section_names, sizeof(section_names));

    write_section(p + shoff + ELF_SECTION_SIZE, section_name_offsets[1],
                  SHT_PROGBITS, SHF_ALLOC | SHF_EXECINSTR, (uint32_t)text_off,
                  (uint32_t)text_size, 0, 0, 4, 0);
    write_section(p + shoff + 2u * ELF_SECTION_SIZE, section_name_offsets[2],
                  SHT_REL, 0, (uint32_t)rel_off, (uint32_t)rel_bytes,
                  3, 1, 4, ELF_REL_SIZE);
    write_section(p + shoff + 3u * ELF_SECTION_SIZE, section_name_offsets[3],
                  SHT_SYMTAB, 0, (uint32_t)sym_off,
                  (uint32_t)(sym_count * ELF_SYMBOL_SIZE),
                  4, 2, 4, ELF_SYMBOL_SIZE);
    write_section(p + shoff + 4u * ELF_SECTION_SIZE, section_name_offsets[4],
                  SHT_STRTAB, 0, (uint32_t)str_off, (uint32_t)strtab_size,
                  0, 0, 1, 0);
    write_section(p + shoff + 5u * ELF_SECTION_SIZE, section_name_offsets[5],
                  SHT_STRTAB, 0, (uint32_t)shstr_off,
                  (uint32_t)sizeof(section_names), 0, 0, 1, 0);
    result = TCC_MIPS_ELF32_OK;
    return result;
}
