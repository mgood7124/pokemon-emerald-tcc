/*
 * Small ARMv4T Thumb-1 machine-code emission layer.
 *
 * This is an executable-code-generation boundary for backend bring-up. It
 * currently emits only tiny leaf return sequences; it is not yet the C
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

#endif
