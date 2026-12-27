#include "thumb1-encode.h"

#define REG_LO(r) ((r) < 8)

int thumb1_mov_imm(uint16_t *out, unsigned rd, unsigned imm8)
{
    if (!out || rd > 7 || imm8 > 255) return 0;
    *out = (uint16_t)(0x2000u | (rd << 8) | imm8);
    return 1;
}

int thumb1_add_imm(uint16_t *out, unsigned rd, unsigned imm8)
{
    if (!out || rd > 7 || imm8 > 255) return 0;
    *out = (uint16_t)(0x3000u | (rd << 8) | imm8);
    return 1;
}

int thumb1_sub_imm(uint16_t *out, unsigned rd, unsigned imm8)
{
    if (!out || rd > 7 || imm8 > 255) return 0;
    *out = (uint16_t)(0x3800u | (rd << 8) | imm8);
    return 1;
}

/* Thumb-1 ALU register operations, opcode 0..15 (AND through MVN). */
int thumb1_alu_reg(uint16_t *out, unsigned opcode, unsigned rd, unsigned rs)
{
    if (!out || opcode > 15 || rd > 7 || rs > 7) return 0;
    *out = (uint16_t)(0x4000u | (opcode << 6) | (rs << 3) | rd);
    return 1;
}

int thumb1_bx(uint16_t *out, unsigned rm)
{
    if (!out || rm > 15) return 0;
    *out = (uint16_t)(0x4700u | (rm << 3));
    return 1;
}

int thumb1_push(uint16_t *out, uint16_t low_regs, int include_lr)
{
    if (!out || (low_regs & 0xff00u)) return 0;
    *out = (uint16_t)(0xb400u | low_regs | (include_lr ? 0x100u : 0));
    return 1;
}

int thumb1_pop(uint16_t *out, uint16_t low_regs, int include_pc)
{
    if (!out || (low_regs & 0xff00u)) return 0;
    *out = (uint16_t)(0xbc00u | low_regs | (include_pc ? 0x100u : 0));
    return 1;
}

/* Offset is relative to Thumb PC (address of instruction + 4). */
int thumb1_branch(uint16_t *out, int byte_offset)
{
    int displacement;
    if (!out || (byte_offset & 1)) return 0;
    displacement = byte_offset >> 1;
    if (displacement < -1024 || displacement > 1023) return 0;
    *out = (uint16_t)(0xe000u | ((unsigned)displacement & 0x7ffu));
    return 1;
}

/* width is 1, 2, or 4 bytes; immediate offsets are scaled by width. */
int thumb1_ldr_str_imm(uint16_t *out, int load, unsigned rd,
                       unsigned rb, unsigned byte_offset, unsigned width)
{
    unsigned max_scaled;
    unsigned opcode;
    if (!out || rd > 7 || rb > 7 ||
        (width != 1 && width != 2 && width != 4)) return 0;
    if (byte_offset % width) return 0;
    max_scaled = width == 1 ? 31 : 127;
    if (byte_offset / width > max_scaled) return 0;
    if (width == 1) opcode = load ? 0x7800u : 0x7000u;
    else if (width == 2) opcode = load ? 0x8800u : 0x8000u;
    else opcode = load ? 0x6800u : 0x6000u;
    *out = (uint16_t)(opcode | ((byte_offset / width) << 6) |
                      (rb << 3) | rd);
    return 1;
}
