/* MIPS O32 ABI conventions used by the PSP Allegrex target.
 * These definitions are groundwork for code generation, not a complete ABI.
 */
#ifndef TCC_MIPS_ABI_H
#define TCC_MIPS_ABI_H
#include <stdint.h>

enum {
    TCC_MIPS_REG_ZERO = 0,
    TCC_MIPS_REG_AT = 1,
    TCC_MIPS_REG_V0 = 2,
    TCC_MIPS_REG_V1 = 3,
    TCC_MIPS_REG_A0 = 4,
    TCC_MIPS_REG_A1 = 5,
    TCC_MIPS_REG_A2 = 6,
    TCC_MIPS_REG_A3 = 7,
    TCC_MIPS_REG_T0 = 8,
    TCC_MIPS_REG_T9 = 25,
    TCC_MIPS_REG_GP = 28,
    TCC_MIPS_REG_SP = 29,
    TCC_MIPS_REG_FP = 30,
    TCC_MIPS_REG_RA = 31,
    TCC_MIPS_O32_ARG_REGS = 4,
    TCC_MIPS_O32_ARG_HOME_BYTES = 16,
    TCC_MIPS_O32_STACK_ALIGN = 8,
    TCC_MIPS_O32_WORD_BYTES = 4
};

/* Returns the argument's ABI location.
 * First four word-sized argument slots use a0-a3; later slots are on stack
 * beginning at caller-SP+16 (after the four argument home slots).
 */
int tcc_mips_o32_arg_location(unsigned argument_index,
                              unsigned *register_number,
                              uint32_t *stack_offset);

/* Number of bytes required for stack-passed arguments, excluding the
 * mandatory 16-byte home area already included by frame_size(). */
int tcc_mips_o32_outgoing_arg_bytes(unsigned argument_count,
                                    uint32_t *stack_bytes);

/* Compute an aligned frame containing the mandatory argument home area,
 * outgoing stack arguments, locals, and saved registers.
 */
int tcc_mips_o32_frame_size(uint32_t outgoing_stack_bytes,
                            uint32_t local_bytes,
                            uint32_t saved_register_bytes,
                            uint32_t *frame_size);
#endif
