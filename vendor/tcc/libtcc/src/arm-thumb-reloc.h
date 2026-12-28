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
#endif
