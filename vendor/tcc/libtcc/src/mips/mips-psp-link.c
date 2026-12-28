#include "mips-psp-link.h"
#include "mips-reloc.h"

#include <stdlib.h>
#include <string.h>

static uint32_t get32le(const uint8_t *p)
{
    return (uint32_t)p[0] | ((uint32_t)p[1] << 8) |
           ((uint32_t)p[2] << 16) | ((uint32_t)p[3] << 24);
}

static void put32le(uint8_t *p, uint32_t value)
{
    p[0] = (uint8_t)value;
    p[1] = (uint8_t)(value >> 8);
    p[2] = (uint8_t)(value >> 16);
    p[3] = (uint8_t)(value >> 24);
}

static int add_u32(uint32_t a, uint32_t b, uint32_t *out)
{
    if (b > UINT32_MAX - a)
        return 0;
    *out = a + b;
    return 1;
}

static int symbol_address(const TCCMipsElf32Symbol *symbols,
                          size_t symbol_count, uint32_t index,
                          const TCCMipsPspLinkConfig *config,
                          uint32_t *address)
{
    const TCCMipsElf32Symbol *symbol;
    if (index >= symbol_count)
        return 0;
    symbol = &symbols[index];
    if (symbol->section_index == TCC_MIPS_ELF32_SHN_TEXT)
        return add_u32(config->load_address, symbol->value, address);
    if (symbol->section_index != TCC_MIPS_ELF32_SHN_UNDEF ||
        config->resolve_symbol == NULL)
        return 0;
    return config->resolve_symbol(config->resolve_opaque, symbol->name,
                                  address);
}

static int signed_addend(uint32_t word, unsigned type, int32_t *addend)
{
    uint32_t field = word & 0xffffu;
    if (type == TCC_MIPS_R_32) {
        *addend = (int32_t)word;
    } else if (type == TCC_MIPS_R_26) {
        *addend = (int32_t)((word & 0x03ffffffu) << 2);
    } else if (type == TCC_MIPS_R_PC16) {
        *addend = (int32_t)(int16_t)field * 4;
    } else {
        *addend = (int32_t)(int16_t)field;
    }
    return 1;
}

int tcc_mips_psp_link_text(const uint8_t *text, size_t text_size,
                           const TCCMipsElf32Symbol *symbols,
                           size_t symbol_count,
                           const TCCMipsElf32Relocation *relocations,
                           size_t relocation_count,
                           const TCCMipsPspLinkConfig *config,
                           uint8_t *output, size_t capacity,
                           size_t *written)
{
    uint8_t *linked;
    size_t i, j;
    int result = TCC_MIPS_ELF32_INVALID;
    TCCMipsPspElf32ImageConfig image;

    if (written == NULL || config == NULL ||
        (text_size != 0 && text == NULL) ||
        (symbol_count != 0 && symbols == NULL) ||
        (relocation_count != 0 && relocations == NULL) ||
        config->entry_offset >= text_size || (config->entry_offset & 3u) ||
        (config->load_address & 0xfffu) != 0 ||
        text_size > UINT32_MAX ||
        text_size > UINT32_MAX - config->load_address)
        return TCC_MIPS_ELF32_INVALID;
    *written = 0;
    linked = (uint8_t *)malloc(text_size ? text_size : 1u);
    if (linked == NULL)
        return TCC_MIPS_ELF32_OVERFLOW;
    if (text_size)
        memcpy(linked, text, text_size);

    for (i = 0; i < relocation_count; ++i) {
        const TCCMipsElf32Relocation *rel = &relocations[i];
        uint32_t symbol, place, word, value;
        int32_t addend;
        if (rel->offset > text_size || text_size - rel->offset < 4u ||
            (rel->offset & 3u) ||
            !symbol_address(symbols, symbol_count, rel->symbol_index,
                            config, &symbol) ||
            !add_u32(config->load_address, rel->offset, &place)) {
            result = TCC_MIPS_ELF32_INVALID;
            goto done;
        }
        word = get32le(linked + rel->offset);

        if (rel->type == TCC_MIPS_R_HI16) {
            size_t lo;
            int found = 0;
            for (lo = i + 1u; lo < relocation_count; ++lo) {
                uint32_t low_word, combined;
                if (relocations[lo].symbol_index != rel->symbol_index ||
                    relocations[lo].type != TCC_MIPS_R_LO16)
                    continue;
                if (relocations[lo].offset > text_size ||
                    text_size - relocations[lo].offset < 4u ||
                    (relocations[lo].offset & 3u)) {
                    result = TCC_MIPS_ELF32_INVALID;
                    goto done;
                }
                low_word = get32le(linked + relocations[lo].offset);
                combined = (word & 0xffffu) << 16;
                combined += (uint32_t)(int32_t)(int16_t)(low_word & 0xffffu);
                value = symbol + combined;
                if (!tcc_mips_reloc_apply(TCC_MIPS_R_HI16, &word, value, place)) {
                    result = TCC_MIPS_ELF32_INVALID;
                    goto done;
                }
                put32le(linked + rel->offset, word);
                if (!add_u32(config->load_address, relocations[lo].offset, &place)) {
                    result = TCC_MIPS_ELF32_OVERFLOW;
                    goto done;
                }
                if (!tcc_mips_reloc_apply(TCC_MIPS_R_LO16, &low_word, value, place)) {
                    result = TCC_MIPS_ELF32_INVALID;
                    goto done;
                }
                put32le(linked + relocations[lo].offset, low_word);
                found = 1;
                break;
            }
            if (!found) {
                result = TCC_MIPS_ELF32_INVALID;
                goto done;
            }
            continue;
        }
        if (rel->type == TCC_MIPS_R_LO16) {
            int paired = 0;
            for (j = 0; j < i; ++j)
                if (relocations[j].symbol_index == rel->symbol_index &&
                    relocations[j].type == TCC_MIPS_R_HI16)
                    paired = 1;
            if (paired)
                continue;
        }
        signed_addend(word, rel->type, &addend);
        value = symbol + (uint32_t)addend;
        if (!tcc_mips_reloc_apply(rel->type, &word, value, place)) {
            result = TCC_MIPS_ELF32_INVALID;
            goto done;
        }
        put32le(linked + rel->offset, word);
    }

    image.load_address = config->load_address;
    image.machine_flags = 0;
    image.entry_offset = config->entry_offset;
    result = tcc_mips_psp_elf32_write_image(linked, text_size, NULL, 0, 0,
                                             &image, output, capacity, written);
done:
    free(linked);
    return result;
}
