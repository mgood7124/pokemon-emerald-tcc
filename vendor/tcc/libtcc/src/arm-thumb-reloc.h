#ifndef TCC_ARM_THUMB_RELOC_H
#define TCC_ARM_THUMB_RELOC_H
#include <stdint.h>

/* displacement is S + A - P; Thumb's architectural PC is P + 4. */
static inline int arm_thumb_reloc_pc11(uint16_t instruction,
                                       int64_t displacement,
                                       uint16_t *result)
{
    int64_t pc_relative;
    if (!result || (instruction & 0xf800u) != 0xe000u) return 0;
    pc_relative = displacement - 4;
    if ((pc_relative & 1) || pc_relative < -2048 || pc_relative > 2046) return 0;
    *result = (uint16_t)((instruction & 0xf800u) |
                         (((uint16_t)(pc_relative >> 1)) & 0x07ffu));
    return 1;
}

static inline int arm_thumb_reloc_pc9(uint16_t instruction,
                                      int64_t displacement,
                                      uint16_t *result)
{
    int64_t pc_relative;
    if (!result || (instruction & 0xf000u) != 0xd000u ||
        ((instruction >> 8) & 0x0fu) >= 0x0eu) return 0;
    pc_relative = displacement - 4;
    if ((pc_relative & 1) || pc_relative < -256 || pc_relative > 254) return 0;
    *result = (uint16_t)((instruction & 0xff00u) |
                         (((uint16_t)(pc_relative >> 1)) & 0x00ffu));
    return 1;
}
/* Decode the implicit signed ARMv4T Thumb BL addend (A). The two
   imm11 fields form a signed 22-bit halfword displacement. */
static inline int arm_thumb_reloc_bl22_addend(uint16_t first, uint16_t second,
                                               int64_t *addend)
{
    int64_t value;
    if (!addend || (first & 0xf800u) != 0xf000u ||
        (second & 0xf800u) != 0xf800u)
        return 0;
    value = (int64_t)(((first & 0x07ffu) << 11) |
                      (second & 0x07ffu));
    if (value & 0x200000)
        value -= 0x400000;
    *addend = value * 2;
    return 1;
}

/* Patch the ARMv4T two-halfword Thumb BL encoding (not Thumb-2 BL).
   displacement is S + A - P; the architectural Thumb PC is P + 4. */
static inline int arm_thumb_reloc_bl22(uint16_t first, uint16_t second,
                                       int64_t displacement,
                                       uint16_t *patched_first,
                                       uint16_t *patched_second)
{
    int64_t pc_relative;
    if (!patched_first || !patched_second ||
        (first & 0xf800u) != 0xf000u ||
        (second & 0xf800u) != 0xf800u)
        return 0;
    pc_relative = displacement - 4;
    if ((pc_relative & 1) ||
        pc_relative < -4194304 || pc_relative > 4194302)
        return 0;
    *patched_first = (uint16_t)(0xf000u |
        (((uint64_t)pc_relative >> 12) & 0x07ffu));
    *patched_second = (uint16_t)(0xf800u |
        (((uint64_t)pc_relative >> 1) & 0x07ffu));
    return 1;
}

#endif
