#ifndef TCC_MIPS_ELF32_H
#define TCC_MIPS_ELF32_H

#include <stddef.h>
#include <stdint.h>

#define TCC_MIPS_ELF32_SHN_UNDEF 0u
#define TCC_MIPS_ELF32_SHN_TEXT  1u
#define TCC_MIPS_ELF32_STB_GLOBAL 1u
#define TCC_MIPS_ELF32_STB_WEAK   2u
#define TCC_MIPS_ELF32_STT_NOTYPE 0u
#define TCC_MIPS_ELF32_STT_OBJECT 1u
#define TCC_MIPS_ELF32_STT_FUNC   2u

typedef struct {
    const char *name;
    uint32_t value;
    uint32_t size;
    uint8_t info;       /* ELF st_info; binding must be GLOBAL or WEAK. */
    uint8_t other;
    uint16_t section_index; /* UNDEF or the object's .text section (1). */
} TCCMipsElf32Symbol;

typedef struct {
    uint32_t offset;       /* Byte offset in .text. */
    uint32_t symbol_index; /* Zero-based index in the caller's symbol array. */
    uint8_t type;          /* R_MIPS_* relocation number. */
} TCCMipsElf32Relocation;

enum {
    TCC_MIPS_ELF32_OK = 0,
    TCC_MIPS_ELF32_INVALID = -1,
    TCC_MIPS_ELF32_OVERFLOW = -2,
    TCC_MIPS_ELF32_BUFFER_TOO_SMALL = -3
};

/*
 * Write a little-endian ELF32/MIPS ET_REL object containing .text,
 * .rel.text, .symtab, .strtab and .shstrtab.
 *
 * The symbol table contains the mandatory null and local .text section
 * symbols followed by caller symbols. Caller symbols must be GLOBAL or WEAK
 * and may be undefined or defined in .text. Relocation symbol_index values
 * address the caller array (not the two implicit symbols).
 *
 * Pass output=NULL/capacity=0 to obtain the required size. On
 * BUFFER_TOO_SMALL, *written receives the required size. The writer emits
 * standard ELF32_R_INFO (symbol << 8 | relocation type); compound MIPS
 * special-symbol fields are not currently supported.
 */
int tcc_mips_elf32_write(const uint8_t *text, size_t text_size,
                         const TCCMipsElf32Symbol *symbols, size_t symbol_count,
                         const TCCMipsElf32Relocation *relocations,
                         size_t relocation_count,
                         uint8_t *output, size_t capacity, size_t *written);

#endif
