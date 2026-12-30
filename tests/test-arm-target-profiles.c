#include <assert.h>
#include "arm-target.h"

#if defined(TEST_AARCH32)
#ifndef TCC_ARM_TARGET_AARCH32
#error "AArch32 profile was not selected"
#endif
#if !TCC_ARM_HAS_ARM_STATE || !TCC_ARM_HAS_THUMB1
#error "AArch32 must retain ARM and Thumb-1 ISA capability"
#endif
#if TCC_CPU_VERSION >= 7
#if !TCC_ARM_HAS_THUMB2
#error "ARMv7+ must expose Thumb-2 ISA capability"
#endif
#else
#if TCC_ARM_HAS_THUMB2
#error "Pre-ARMv7 must not expose Thumb-2"
#endif
#endif
#elif defined(TEST_AARCH64)
#ifndef TCC_ARM_TARGET_AARCH64
#error "AArch64 profile was not selected"
#endif
#if TCC_ARM_HAS_ARM_STATE || TCC_ARM_HAS_THUMB1 || TCC_ARM_HAS_THUMB2
#error "AArch64 must not inherit AArch32 execution states"
#endif
#else
#error "Select a target profile for this test"
#endif

int main(void) { return 0; }
