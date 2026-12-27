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
        !thumb1_add_sub_reg(&add, 0, 0, 1, 0, 0) ||
        !thumb1_bx(&bx, 14))
        return 0;
    thumb1_write16(out, add);
    thumb1_write16(out + 2, bx);
    return 4;
}

/* operation: 0 ADD, 1 SUB, 2 AND, 3 EOR, 4 ORR, 5 MUL, 6 BIC. */
size_t thumb1_codegen_return_binary_args(uint8_t *out, size_t capacity,
                                         unsigned operation)
{
    uint16_t op, bx;
    int valid;
    if (!out || capacity < 4) return 0;
    switch (operation) {
    case 0: valid = thumb1_add_sub_reg(&op, 0, 0, 1, 0, 0); break;
    case 1: valid = thumb1_add_sub_reg(&op, 0, 0, 1, 1, 0); break;
    case 2: valid = thumb1_alu_reg(&op, 0, 0, 1); break;
    case 3: valid = thumb1_alu_reg(&op, 1, 0, 1); break;
    case 4: valid = thumb1_alu_reg(&op, 12, 0, 1); break;
    case 5: valid = thumb1_alu_reg(&op, 13, 0, 1); break;
    case 6: valid = thumb1_alu_reg(&op, 14, 0, 1); break;
    default: return 0;
    }
    if (!valid || !thumb1_bx(&bx, 14)) return 0;
    thumb1_write16(out, op);
    thumb1_write16(out + 2, bx);
    return 4;
}
