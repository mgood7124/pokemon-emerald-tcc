/*
 * Small ARMv4T Thumb-1 machine-code emission layer.
 *
 * This is an executable-code-generation boundary for backend bring-up. It
 * currently emits tiny leaf-function sequences; it is not yet the TCC
 * compiler's general-purpose ARM backend.
 */
#ifndef TCC_THUMB1_CODEGEN_H
#define TCC_THUMB1_CODEGEN_H

#include <stddef.h>
#include <stdint.h>

/* Emit "mov r0, #imm8; bx lr". Returns emitted byte count, or 0 on error. */
size_t thumb1_codegen_return_imm8(uint8_t *out, size_t capacity, unsigned imm8);

/* Emit "mov r0, rN; bx lr" (or just "bx lr" when N is r0). */
size_t thumb1_codegen_return_reg(uint8_t *out, size_t capacity, unsigned reg);

/*
 * Emit "mov r0, #lhs; add r0, #rhs; bx lr".
 * This is a deliberately small arithmetic leaf-function lowering primitive.
 * Both operands must fit the Thumb-1 imm8 encoding.
 */
size_t thumb1_codegen_return_sum_imm8(uint8_t *out, size_t capacity,
                                      unsigned lhs, unsigned rhs);

/* Emit the AAPCS two-argument leaf: add r0, r0, r1; bx lr. */
size_t thumb1_codegen_return_sum_args(uint8_t *out, size_t capacity);

/* Emit ADD, SUB, AND, EOR, ORR, MUL or BIC on AAPCS arguments r0/r1. */
size_t thumb1_codegen_return_binary_args(uint8_t *out, size_t capacity,
                                         unsigned operation);

#endif
