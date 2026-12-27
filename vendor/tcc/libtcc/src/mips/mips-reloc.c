#include "mips-reloc.h"

static int fits_signed16(int32_t value)
{
    return value >= -32768 && value <= 32767;
}

int tcc_mips_reloc_apply(unsigned type, uint32_t *word,
                         uint32_t value, uint32_t place)
{
    uint32_t result;
    int64_t displacement;

    if (!word)
        return 0;

    switch (type) {
    case TCC_MIPS_R_32:
        result = value;
        break;
    case TCC_MIPS_R_26:
        /* Preserve opcode; J-format stores word address within PC+4 region. */
        if ((value & 3u) ||
            (((place + 4u) ^ value) & 0xf0000000u))
            return 0;
        result = (*word & 0xfc000000u) | ((value >> 2) & 0x03ffffffu);
        break;
    case TCC_MIPS_R_HI16:
        /* HI16 is rounded because LO16 is sign-extended by the CPU. */
        result = (*word & 0xffff0000u) |
                 (((value + 0x8000u) >> 16) & 0xffffu);
        break;
    case TCC_MIPS_R_LO16:
        result = (*word & 0xffff0000u) | (value & 0xffffu);
        break;
    case TCC_MIPS_R_PC16:
        displacement = (int64_t)(uint64_t)value -
                       (int64_t)(uint64_t)place - 4;
        if ((displacement & 3) != 0)
            return 0;
        displacement /= 4;
        if (displacement < -32768 || displacement > 32767)
            return 0;
        result = (*word & 0xffff0000u) |
                 ((uint32_t)(int32_t)displacement & 0xffffu);
        break;
    default:
        return 0;
    }

    *word = result;
    return 1;
}
