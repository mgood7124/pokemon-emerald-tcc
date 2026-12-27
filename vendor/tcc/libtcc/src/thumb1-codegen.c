#include "thumb1-codegen.h"
#include "thumb1-encode.h"

static void thumb1_write16(uint8_t *out, uint16_t instruction)
{
    out[0] = (uint8_t)instruction;
    out[1] = (uint8_t)(instruction >> 8);
}

size_t thumb1_codegen_return_imm8(uint8_t *out, size_t capacity, unsigned imm8)
{
    uint16_t mov, bx;
    if (!out || capacity < 4 || !thumb1_mov_imm(&mov, 0, imm8) ||
        !thumb1_bx(&bx, 14))
        return 0;
    thumb1_write16(out, mov);
    thumb1_write16(out + 2, bx);
    return 4;
}

size_t thumb1_codegen_return_reg(uint8_t *out, size_t capacity, unsigned reg)
{
    uint16_t mov, bx;
    size_t length = reg == 0 ? 2 : 4;
    if (!out || capacity < length || reg > 7 || !thumb1_bx(&bx, 14))
        return 0;
    if (reg != 0) {
        if (!thumb1_hi_reg(&mov, 2, 0, reg))
            return 0;
        thumb1_write16(out, mov);
        thumb1_write16(out + 2, bx);
    } else {
        thumb1_write16(out, bx);
    }
    return length;
}

size_t thumb1_codegen_return_sum_imm8(uint8_t *out, size_t capacity,
                                      unsigned lhs, unsigned rhs)
{
    uint16_t mov, add, bx;
    if (!out || capacity < 6 ||
        !thumb1_mov_imm(&mov, 0, lhs) ||
        !thumb1_add_imm(&add, 0, rhs) ||
        !thumb1_bx(&bx, 14))
        return 0;
    thumb1_write16(out, mov);
    thumb1_write16(out + 2, add);
    thumb1_write16(out + 4, bx);
    return 6;
}

/* Emit the AAPCS two-register integer addition leaf: r0 = r0 + r1. */
size_t thumb1_codegen_return_sum_args(uint8_t *out, size_t capacity)
{
    uint16_t add, bx;
    if (!out || capacity < 4 ||
        !thumb1_alu_reg(&add, 12, 0, 1) ||
        !thumb1_bx(&bx, 14))
        return 0;
    thumb1_write16(out, add);
    thumb1_write16(out + 2, bx);
    return 4;
}
