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

/*
 * The push/pop pair contains popcount(saved_regs)+1 words (LR/PC). Add
 * enough local padding that the total frame size is a multiple of 8.
 */
static int thumb1_frame_size(uint16_t saved_regs, unsigned local_bytes,
                             unsigned *frame_bytes)
{
    unsigned count = 1, frame, i;
    if (!frame_bytes || (saved_regs & 0xff00u) || local_bytes > 508u ||
        (local_bytes & 3u) != 0) return 0;
    for (i = 0; i < 8; ++i)
        if (saved_regs & (1u << i)) ++count;
    frame = local_bytes;
    while (((count * 4u + frame) & 7u) != 0) frame += 4u;
    if (frame > 508u || frame < local_bytes) return 0;
    *frame_bytes = frame;
    return 1;
}

size_t thumb1_codegen_prologue(uint8_t *out, size_t capacity,
                               uint16_t saved_regs, unsigned local_bytes)
{
    uint16_t push, adjust;
    unsigned frame;
    size_t length;
    if (!out || !thumb1_frame_size(saved_regs, local_bytes, &frame) ||
        !thumb1_push(&push, saved_regs, 1))
        return 0;
    length = frame ? 4 : 2;
    if (capacity < length) return 0;
    thumb1_write16(out, push);
    if (frame) {
        if (!thumb1_adjust_sp(&adjust, frame, 1)) return 0;
        thumb1_write16(out + 2, adjust);
    }
    return length;
}

size_t thumb1_codegen_epilogue(uint8_t *out, size_t capacity,
                               uint16_t saved_regs, unsigned local_bytes)
{
    uint16_t adjust, pop;
    unsigned frame;
    size_t length;
    if (!out || !thumb1_frame_size(saved_regs, local_bytes, &frame) ||
        !thumb1_pop(&pop, saved_regs, 1))
        return 0;
    length = frame ? 4 : 2;
    if (capacity < length) return 0;
    if (frame) {
        if (!thumb1_adjust_sp(&adjust, frame, 0)) return 0;
        thumb1_write16(out, adjust);
        thumb1_write16(out + 2, pop);
    } else {
        thumb1_write16(out, pop);
    }
    return length;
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

/*
 * Emit an AAPCS comparison predicate: return the selected condition on
 * (r0 - r1) as 1 or 0. condition uses the Thumb-1 condition-code encoding
 * (EQ=0 through LE=13); AL and NV are intentionally rejected.
 */
size_t thumb1_codegen_return_compare_args(uint8_t *out, size_t capacity,
                                          unsigned condition)
{
    uint16_t cmp, branch, zero, one, bx;
    if (!out || capacity < 12 || condition > 13 ||
        !thumb1_alu_reg(&cmp, 10, 0, 1) ||
        !thumb1_cond_branch(&branch, condition, 2) ||
        !thumb1_mov_imm(&zero, 0, 0) ||
        !thumb1_mov_imm(&one, 0, 1) ||
        !thumb1_bx(&bx, 14))
        return 0;
    thumb1_write16(out, cmp);
    thumb1_write16(out + 2, branch);
    thumb1_write16(out + 4, zero);
    thumb1_write16(out + 6, bx);
    thumb1_write16(out + 8, one);
    thumb1_write16(out + 10, bx);
    return 12;
}

/* Emit (r0 == r1) ? 1 : 0. */
size_t thumb1_codegen_return_equal_args(uint8_t *out, size_t capacity)
{
    return thumb1_codegen_return_compare_args(out, capacity, 0);
}
