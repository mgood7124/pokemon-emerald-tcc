/*
 * ARM target-family selection shared by the 32-bit ARM backend and tests.
 *
 * AArch32 and AArch64 are deliberately distinct TCC targets. CPU version
 * selects the AArch32 ISA baseline; it must never change the AArch64 ABI or
 * cause AArch64 sources to be compiled through arm-gen.c.
 */
#ifndef TCC_ARM_TARGET_H
#define TCC_ARM_TARGET_H

#if defined(TCC_TARGET_ARM) && defined(TCC_TARGET_ARM64)
#error "Select exactly one of AArch32 (TCC_TARGET_ARM) or AArch64 (TCC_TARGET_ARM64)"
#endif

#if defined(TCC_TARGET_ARM)
#define TCC_ARM_TARGET_AARCH32 1
#ifndef TCC_CPU_VERSION
#define TCC_CPU_VERSION 4
#endif
#if TCC_CPU_VERSION < 4 || TCC_CPU_VERSION > 8
#error "AArch32 backend supports ARM architecture versions 4 through 8"
#endif
#define TCC_ARM_HAS_ARM_STATE 1
#define TCC_ARM_HAS_THUMB1 1
#if TCC_CPU_VERSION >= 7
#define TCC_ARM_HAS_THUMB2 1
#else
#define TCC_ARM_HAS_THUMB2 0
#endif
#elif defined(TCC_TARGET_ARM64)
#define TCC_ARM_TARGET_AARCH64 1
/* AArch64 is an independent 64-bit ISA/ABI, not ARMv8 AArch32 mode. */
#define TCC_ARM_HAS_ARM_STATE 0
#define TCC_ARM_HAS_THUMB1 0
#define TCC_ARM_HAS_THUMB2 0
#endif

#endif /* TCC_ARM_TARGET_H */
