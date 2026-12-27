#include "thumb1-encode.h"

/* Thumb-1 long BL: signed 23-bit halfword displacement from PC + 4. */
int thumb1_bl(uint16_t *first, uint16_t *second, int byte_offset)
{
    unsigned displacement;
    if (!first || !second || (byte_offset & 1) ||
        byte_offset < -4194304 || byte_offset > 4194302)
        return 0;
    displacement = (unsigned)byte_offset;
    *first = (uint16_t)(0xf000u | ((displacement >> 12) & 0x07ffu));
    *second = (uint16_t)(0xf800u | ((displacement >> 1) & 0x07ffu));
    return 1;
}

/* ARMv4T has no architectural NOP; MOV r8, r8 is the canonical hint-free alias. */
int thumb1_nop(uint16_t *out)
{
    if (!out) return 0;
    *out = 0x46c0u; /* MOV r8, r8 */
    return 1;
}

/* SWI comment field is carried unchanged in bits 7:0. */
int thumb1_swi(uint16_t *out, unsigned comment)
{
    if (!out || comment > 255) return 0;
    *out = (uint16_t)(0xdf00u | comment);
    return 1;
}

int thumb1_cond_branch(uint16_t *out, unsigned condition, int byte_offset)
{
    int displacement;
    if (!out || condition > 13 || (byte_offset & 1)) return 0;
    displacement = byte_offset >> 1;
    if (displacement < -128 || displacement > 127) return 0;
    *out = (uint16_t)(0xd000u | (condition << 8) |
                      ((unsigned)displacement & 0xffu));
    return 1;
}

/* Format 2: ADD/SUB Rd, Rn, Rm or Rd, Rn, #imm3. */
int thumb1_add_sub_reg(uint16_t *out, unsigned rd, unsigned rn,
                       unsigned operand, int subtract, int immediate)
{
    if (!out || rd > 7 || rn > 7 || operand > (immediate ? 7u : 7u))
        return 0;
    *out = (uint16_t)(0x1800u | ((unsigned)!!immediate << 10) |
                      ((unsigned)!!subtract << 9) | (operand << 6) |
                      (rn << 3) | rd);
    return 1;
}

/* LSL/LSR/ASR immediate. Architectural zero encodes 32 for LSR/ASR. */
int thumb1_shift_imm(uint16_t *out, unsigned opcode, unsigned rd,
                     unsigned rm, unsigned amount)
{
    unsigned encoded;
    if (!out || opcode > 2 || rd > 7 || rm > 7 || amount > 32)
        return 0;
    if (opcode == 0) {
        if (amount > 31) return 0;
        encoded = amount;
    } else {
        if (amount == 0) return 0;
        encoded = amount == 32 ? 0 : amount;
    }
    *out = (uint16_t)((opcode << 11) | (encoded << 6) | (rm << 3) | rd);
    return 1;
}

int thumb1_cmp_imm(uint16_t *out, unsigned rn, unsigned imm8)
{
    if (!out || rn > 7 || imm8 > 255) return 0;
    *out = (uint16_t)(0x2800u | (rn << 8) | imm8);
    return 1;
}

/* High-register ADD/CMP/MOV. opcode is 0, 1, or 2 respectively. */
int thumb1_hi_reg(uint16_t *out, unsigned opcode, unsigned rd, unsigned rm)
{
    if (!out || opcode > 2 || rd > 15 || rm > 15) return 0;
    *out = (uint16_t)(0x4400u | (opcode << 8) |
                      ((rd & 8u) << 4) | ((rm & 8u) << 3) |
                      ((rm & 7u) << 3) | (rd & 7u));
    return 1;
}

/* PC-relative literal load: byte_offset is from aligned (PC + 4). */
int thumb1_ldr_literal(uint16_t *out, unsigned rd, unsigned byte_offset)
{
    if (!out || rd > 7 || (byte_offset & 3u) || byte_offset > 1020)
        return 0;
    *out = (uint16_t)(0x4800u | (rd << 8) | (byte_offset >> 2));
    return 1;
}

/* ADR Rd, label: byte_offset is from aligned (PC + 4). */
int thumb1_adr(uint16_t *out, unsigned rd, unsigned byte_offset)
{
    if (!out || rd > 7 || (byte_offset & 3u) || byte_offset > 1020)
        return 0;
    *out = (uint16_t)(0xa000u | (rd << 8) | (byte_offset >> 2));
    return 1;
}



/* ADD Rd, SP, #imm: imm is a byte offset, scaled by four. */
int thumb1_add_sp(uint16_t *out, unsigned rd, unsigned byte_offset)
{
    if (!out || rd > 7 || (byte_offset & 3u) || byte_offset > 1020)
        return 0;
    *out = (uint16_t)(0xa800u | (rd << 8) | (byte_offset >> 2));
    return 1;
}

/* ADD/SUB SP, #imm7*4. */
int thumb1_adjust_sp(uint16_t *out, unsigned byte_offset, int subtract)
{
    if (!out || (byte_offset & 3u) || byte_offset > 508)
        return 0;
    *out = (uint16_t)(0xb000u | (subtract ? 0x0080u : 0) |
                      (byte_offset >> 2));
    return 1;
}

/* LDR/STR Rd, [SP, #imm8*4]. */
int thumb1_ldr_str_sp(uint16_t *out, int load, unsigned rd,
                      unsigned byte_offset)
{
    if (!out || rd > 7 || (byte_offset & 3u) || byte_offset > 1020)
        return 0;
    *out = (uint16_t)((load ? 0x9800u : 0x9000u) |
                      (rd << 8) | (byte_offset >> 2));
    return 1;
}

/* Register-offset transfers: STR/STRH/STRB/LDRSB/LDR/LDRH/LDRB/LDRSH. */
int thumb1_ldr_str_reg(uint16_t *out, int load, unsigned rd, unsigned rb,
                       unsigned ro, unsigned width, int sign_extend)
{
    unsigned opcode;
    if (!out || rd > 7 || rb > 7 || ro > 7 ||
        (width != 1 && width != 2 && width != 4))
        return 0;
    if (sign_extend) {
        if (!load || width == 4) return 0;
        opcode = width == 1 ? 3u : 7u;
    } else if (width == 1) {
        opcode = load ? 6u : 4u;
    } else if (width == 2) {
        opcode = load ? 5u : 2u;
    } else {
        opcode = load ? 1u : 0u;
    }
    *out = (uint16_t)(0x5000u | (opcode << 9) |
                      (ro << 6) | (rb << 3) | rd);
    return 1;
}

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

int thumb1_ldm_stm(uint16_t *out, int load, unsigned rb, uint16_t low_regs)
{
    if (!out || rb > 7 || low_regs == 0 || (low_regs & 0xff00u))
        return 0;
    *out = (uint16_t)((load ? 0xc800u : 0xc000u) |
                      (rb << 8) | low_regs);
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
