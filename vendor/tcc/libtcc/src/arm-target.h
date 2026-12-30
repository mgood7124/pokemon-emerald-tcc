/*
 * ARM target-family selection for the 32-bit ARM backend.
 *
 * This project currently targets AArch32 only. AArch64 is intentionally
 * deferred: it requires a separate 64-bit ISA, ABI and code generator.
 */
#ifndef TCC_ARM_TARGET_H
#define TCC_ARM_TARGET_H

#if defined(TCC_TARGET_ARM)
#define TCC_ARM_TARGET_AARCH32 1
#ifndef TCC_CPU_VERSION
/* Pokémon Emerald's ARM7TDMI baseline is ARMv4T. */
#define TCC_CPU_VERSION 4
#endif
#if TCC_CPU_VERSION < 4 || TCC_CPU_VERSION > 8
#error "AArch32 backend supports ARM architecture versions 4 through 8"
#endif
#define TCC_ARM_HAS_ARM_STATE 1
#define TCC_ARM_HAS_THUMB1 1

/*
 * Register and instruction-stream constraints for the AArch32 backends.
 * Keep these independent of arm-gen.c's legacy virtual-register numbering:
 * ARM state can use the full core register file, while Thumb-1's ordinary
 * three-operand ALU and register-offset memory forms are limited to r0-r7.
 */
#define TCC_ARM_CORE_REG_COUNT       16
#define TCC_ARM_THUMB1_LOW_REG_COUNT 8
#define TCC_ARM_THUMB1_LOW_REG_MASK  0x00ffu
#define TCC_ARM_THUMB1_SCRATCH_REG   12
#define TCC_ARM_ARM_INSN_BYTES       4
#define TCC_ARM_THUMB1_INSN_BYTES    2
#if TCC_CPU_VERSION >= 7
#define TCC_ARM_HAS_THUMB2 1
#else
#define TCC_ARM_HAS_THUMB2 0
#endif
#endif

#endif /* TCC_ARM_TARGET_H */
