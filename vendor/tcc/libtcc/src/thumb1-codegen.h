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

/* ARMv4T Thumb-1 register allocation and AAPCS preservation classes. */
#define THUMB1_REG_ALLOCATABLE_MASK 0x00ffu /* r0-r7 */
#define THUMB1_REG_CALLER_SAVED_MASK 0x000fu /* r0-r3 */
#define THUMB1_REG_CALLEE_SAVED_MASK 0x00f0u /* r4-r7 */

/* Validate an r0-r7 allocation mask and return the r4-r7 subset that
   a generated function must preserve under AAPCS. */
int thumb1_codegen_callee_saved_mask(uint16_t allocated_regs,
                                     uint16_t *saved_regs);

/* Deferred branch records used while laying out Thumb basic blocks. */
typedef struct Thumb1Label { size_t code_offset; int bound; } Thumb1Label;
typedef struct Thumb1BranchFixup { size_t instruction_offset; int condition; } Thumb1BranchFixup;
/* A two-halfword ARMv4T BL call awaiting final code layout. */
typedef struct Thumb1CallFixup { size_t instruction_offset; } Thumb1CallFixup;
/* A literal load awaiting placement of its 32-bit pool word. */
typedef struct Thumb1LiteralFixup {
    size_t instruction_offset;
    uint32_t value;
} Thumb1LiteralFixup;

/* Emit "mov r0, #imm8; bx lr". Returns emitted byte count, or 0 on error. */
size_t thumb1_codegen_return_imm8(uint8_t *out, size_t capacity, unsigned imm8);

/* Emit a return of any 32-bit constant (MOVS or PC-relative literal load). */
size_t thumb1_codegen_return_imm32(uint8_t *out, size_t capacity, uint32_t value);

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

/*
 * Emit an AAPCS Thumb function frame. saved_regs is the r0-r7 mask to
 * preserve; LR is always saved and restored through PC. local_bytes is
 * rounded up as needed so SP remains 8-byte aligned at calls. Adjustments
 * larger than the Thumb-1 immediate range are split into multiple ADD/SUB
 * SP instructions of at most 508 bytes each.
 * Returns total bytes emitted, or 0 for invalid input/capacity.
 */
size_t thumb1_codegen_prologue(uint8_t *out, size_t capacity,
                               uint16_t saved_regs, unsigned local_bytes);
size_t thumb1_codegen_epilogue(uint8_t *out, size_t capacity,
                               uint16_t saved_regs, unsigned local_bytes);

/* Allocation-driven frame helpers derive the callee-saved subset from all
   registers used by a function before emitting its AAPCS-preserving frame. */
size_t thumb1_codegen_prologue_for_allocated(uint8_t *out, size_t capacity,
                                             uint16_t allocated_regs,
                                             unsigned local_bytes);
size_t thumb1_codegen_epilogue_for_allocated(uint8_t *out, size_t capacity,
                                             uint16_t allocated_regs,
                                             unsigned local_bytes);

/* Patch pre-reserved, non-overlapping prologue/epilogue slots after
   allocation. Capacities must be even; unused halfwords are Thumb NOPs.
   Both slots remain unchanged when validation fails. */
int thumb1_codegen_patch_allocated_frame(uint8_t *prologue, size_t prologue_capacity,
                                         uint8_t *epilogue, size_t epilogue_capacity,
                                         uint16_t allocated_regs,
                                         unsigned local_bytes);

/* Emit a comparison predicate using CMP r0,r1 and condition code 0..13. */
size_t thumb1_codegen_return_compare_args(uint8_t *out, size_t capacity,
                                          unsigned condition);

/* Emit (r0 == r1) ? 1 : 0 using EQ. */

/* Compare AAPCS argument r0 with an unsigned imm8 and return a predicate. */
size_t thumb1_codegen_return_compare_imm8(uint8_t *out, size_t capacity,
                                          unsigned immediate,
                                          unsigned condition);
size_t thumb1_codegen_return_equal_args(uint8_t *out, size_t capacity);

/*
 * Indexed load: r0 is the base pointer, r1 the byte offset. Width is 1,
 * 2, or 4; sign_extend is valid only for byte/halfword loads.
 */
size_t thumb1_codegen_return_load_indexed_args(uint8_t *out, size_t capacity,
                                                unsigned width, int sign_extend);

/*
 * Indexed store: r0 is base, r1 byte offset, r2 value. Stores then returns
 * the stored value in r0.
 */
size_t thumb1_codegen_return_store_indexed_args(uint8_t *out, size_t capacity,
                                                 unsigned width);

/* Emit variable LSL, LSR, ASR or ROR: r0 is value, r1 is shift count. */
size_t thumb1_codegen_return_shift_args(uint8_t *out, size_t capacity,
                                        unsigned operation);

/* Emit NEG or MVN on r0. operation is 0 for NEG, 1 for MVN. */
size_t thumb1_codegen_return_unary(uint8_t *out, size_t capacity,
                                   unsigned operation);

/*
 * Patch an existing 16-bit conditional branch (condition 0..13) or an
 * unconditional branch (condition == -1). Offsets are byte offsets from
 * the beginning of code; the encoded displacement is target - (site + 4).
 * Both locations must be aligned and inside the emitted code buffer.
 */
int thumb1_codegen_patch_branch(uint8_t *code, size_t code_size,
                                size_t instruction_offset,
                                size_t target_offset, int condition);

/*
 * Emit a PC-relative LDR literal placeholder and later append/patch its
 * 32-bit pool word. Resolution emits a branch around the pool and inserts
 * a Thumb NOP when needed to align the word. Failure is atomic.
 */
int thumb1_codegen_emit_literal_load(uint8_t *code, size_t capacity,
                                     size_t *code_size, unsigned rd,
                                     uint32_t value,
                                     Thumb1LiteralFixup *fixup);
int thumb1_codegen_resolve_literal_pool(uint8_t *code, size_t capacity,
                                        size_t *code_size,
                                        const Thumb1LiteralFixup *fixups,
                                        size_t fixup_count);
int thumb1_codegen_resolve_literal_load(uint8_t *code, size_t capacity,
                                        size_t *code_size,
                                        const Thumb1LiteralFixup *fixup);

/* Resolve PC-relative LDR literal and ADR instructions after layout. */
int thumb1_codegen_patch_ldr_literal(uint8_t *code, size_t code_size,
                                     size_t instruction_offset,
                                     size_t literal_offset);
int thumb1_codegen_patch_adr(uint8_t *code, size_t code_size,
                             size_t instruction_offset, size_t target_offset);

/* Initialize/bind labels and emit/resolve forward or backward branches. */
void thumb1_codegen_label_init(Thumb1Label *label);
int thumb1_codegen_bind_label(Thumb1Label *label, size_t code_offset, size_t code_size);
int thumb1_codegen_emit_branch(uint8_t *code, size_t capacity, size_t *code_size, int condition, Thumb1BranchFixup *fixup);
int thumb1_codegen_resolve_branch(uint8_t *code, size_t code_size, const Thumb1BranchFixup *fixup, const Thumb1Label *label);

/* Emit and resolve a two-halfword Thumb BL call after code layout. */
int thumb1_codegen_emit_call(uint8_t *code, size_t capacity, size_t *code_size,
                             Thumb1CallFixup *fixup);
int thumb1_codegen_resolve_call(uint8_t *code, size_t code_size,
                                const Thumb1CallFixup *fixup,
                                const Thumb1Label *label);

/* Emit an AAPCS-aligned wrapper: save r4/LR, BL callee, restore r4/PC.
   The call fixup can be resolved after the callee's label is bound. */
int thumb1_codegen_emit_call_wrapper(uint8_t *code, size_t capacity,
                                     size_t *code_size,
                                     Thumb1CallFixup *fixup);

/* General non-leaf frame wrapper; saves selected r0-r7 plus LR. */
int thumb1_codegen_emit_framed_call(uint8_t *code, size_t capacity,
                                    size_t *code_size, uint16_t saved_regs,
                                    unsigned local_bytes,
                                    Thumb1CallFixup *fixup);

/* Append an SP-relative 32-bit local load/store. byte_offset is from
   the current SP and must be word-aligned and within Thumb-1's 1020-byte
   range. The stream length is unchanged on failure. */
int thumb1_codegen_emit_sp_word_access(uint8_t *code, size_t capacity,
                                       size_t *code_size, int load,
                                       unsigned rd, unsigned byte_offset);

/* Spill AAPCS argument r0 to a stack local, apply NEG or MVN (0/1),
   then restore the frame and return the result. */
size_t thumb1_codegen_return_local_unary_arg(uint8_t *out, size_t capacity,
                                              unsigned operation);

/* Emit a stack-local round trip: save argument r0 to [sp], reload it,
   restore the frame, and return the value in r0. */
size_t thumb1_codegen_return_local_word_arg(uint8_t *out, size_t capacity);

/* Spill AAPCS r0/r1 to separate locals, reload, apply operation 0..10
   (ADD, SUB, AND, EOR, ORR, MUL, BIC, LSL, LSR, ASR, ROR), and return the result. */
size_t thumb1_codegen_return_local_binary_args(uint8_t *out, size_t capacity,
                                                unsigned operation);

/* Convenience ADD specialization of the local binary operation helper. */
size_t thumb1_codegen_return_local_sum_args(uint8_t *out, size_t capacity);

/* Emit one low-register Thumb-1 ALU instruction.
   Operations: 0 ADD, 1 SUB, 2 AND, 3 EOR, 4 ORR, 5 MUL, 6 BIC.
   The destination is also the first input for every operation. */
/* Emit variable LSL, LSR or ASR; destination is also the value input. */
int thumb1_codegen_shift_reg(uint16_t *instruction, unsigned operation,
                             unsigned destination, unsigned source);

int thumb1_codegen_alu_reg(uint16_t *instruction, unsigned operation,
                           unsigned destination, unsigned source);

/* Emit ADD, SUB, AND, EOR, ORR, MUL or BIC on AAPCS arguments r0/r1. */
size_t thumb1_codegen_return_binary_args(uint8_t *out, size_t capacity,
                                         unsigned operation);

#endif
