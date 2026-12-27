/*
 * ARMv4T Thumb-1 instruction encoding primitives.
 *
 * These helpers deliberately operate on 16-bit instruction halfwords and
 * return failure for operands outside the Thumb-1 encoding range. They are
 * an independently tested foundation; they are not yet wired into arm-gen.c.
 */
#ifndef TCC_THUMB1_ENCODE_H
#define TCC_THUMB1_ENCODE_H

#include <stdint.h>

int thumb1_mov_imm(uint16_t *out, unsigned rd, unsigned imm8);
int thumb1_add_imm(uint16_t *out, unsigned rd, unsigned imm8);
int thumb1_sub_imm(uint16_t *out, unsigned rd, unsigned imm8);
int thumb1_alu_reg(uint16_t *out, unsigned opcode, unsigned rd, unsigned rs);
int thumb1_bx(uint16_t *out, unsigned rm);
int thumb1_push(uint16_t *out, uint16_t low_regs, int include_lr);
int thumb1_pop(uint16_t *out, uint16_t low_regs, int include_pc);
int thumb1_branch(uint16_t *out, int byte_offset);
int thumb1_ldr_str_imm(uint16_t *out, int load, unsigned rd,
                       unsigned rb, unsigned byte_offset, unsigned width);

#endif
