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

/* ARMv4T Thumb-1 instruction families used by a compact GBA backend. */
/* ARMv4T two-halfword BL with signed PC-relative byte displacement. */
int thumb1_bl(uint16_t *first, uint16_t *second, int byte_offset);

int thumb1_cond_branch(uint16_t *out, unsigned condition, int byte_offset);
/* Software interrupt with the ARMv4T 8-bit comment field. */
int thumb1_swi(uint16_t *out, unsigned comment);
/* ARMv4T-compatible NOP alias: MOV r8, r8. */
int thumb1_nop(uint16_t *out);
int thumb1_add_sub_reg(uint16_t *out, unsigned rd, unsigned rn,
                       unsigned operand, int subtract, int immediate);
int thumb1_shift_imm(uint16_t *out, unsigned opcode, unsigned rd,
                     unsigned rm, unsigned amount);
int thumb1_cmp_imm(uint16_t *out, unsigned rn, unsigned imm8);
int thumb1_hi_reg(uint16_t *out, unsigned opcode, unsigned rd, unsigned rm);
int thumb1_ldr_literal(uint16_t *out, unsigned rd, unsigned byte_offset);
int thumb1_adr(uint16_t *out, unsigned rd, unsigned byte_offset);
int thumb1_add_sp(uint16_t *out, unsigned rd, unsigned byte_offset);
int thumb1_adjust_sp(uint16_t *out, unsigned byte_offset, int subtract);
int thumb1_ldr_str_sp(uint16_t *out, int load, unsigned rd, unsigned byte_offset);
int thumb1_ldr_str_reg(uint16_t *out, int load, unsigned rd, unsigned rb,
                       unsigned ro, unsigned width, int sign_extend);

int thumb1_mov_imm(uint16_t *out, unsigned rd, unsigned imm8);
int thumb1_add_imm(uint16_t *out, unsigned rd, unsigned imm8);
int thumb1_sub_imm(uint16_t *out, unsigned rd, unsigned imm8);
int thumb1_alu_reg(uint16_t *out, unsigned opcode, unsigned rd, unsigned rs);
int thumb1_bx(uint16_t *out, unsigned rm);
int thumb1_push(uint16_t *out, uint16_t low_regs, int include_lr);
/* LDMIA/STMIA with a non-empty low-register list (writeback semantics). */
int thumb1_ldm_stm(uint16_t *out, int load, unsigned rb, uint16_t low_regs);
int thumb1_pop(uint16_t *out, uint16_t low_regs, int include_pc);
int thumb1_branch(uint16_t *out, int byte_offset);
int thumb1_ldr_str_imm(uint16_t *out, int load, unsigned rd,
                       unsigned rb, unsigned byte_offset, unsigned width);

#endif
