#include <assert.h>
#include "arm-target.h"

#ifndef TEST_AARCH32
#error "Select an AArch32 CPU profile for this test"
#endif
#ifndef TCC_ARM_TARGET_AARCH32
#error "AArch32 profile was not selected"
#endif
#if !TCC_ARM_HAS_ARM_STATE || !TCC_ARM_HAS_THUMB1
#error "AArch32 must retain ARM and Thumb-1 ISA capability"
#endif

#if TCC_ARM_CORE_REG_COUNT != 16
#error "AArch32 must describe all sixteen architectural registers"
#endif
#if TCC_ARM_THUMB1_LOW_REG_COUNT != 8 || TCC_ARM_THUMB1_LOW_REG_MASK != 0x00ffu
#error "Thumb-1 low-register constraints are incorrect"
#endif
#if TCC_ARM_THUMB1_SCRATCH_REG != 12
#error "Expected r12 as the AArch32 inter-procedure scratch register"
#endif
#if TCC_ARM_ARM_INSN_BYTES != 4 || TCC_ARM_THUMB1_INSN_BYTES != 2
#error "ARM and Thumb instruction widths must remain distinct"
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

int main(void)
{
    /* Thumb-1's low-register mask must exclude SP, LR and PC. */
    assert((TCC_ARM_THUMB1_LOW_REG_MASK & (1u << 13)) == 0);
    assert((TCC_ARM_THUMB1_LOW_REG_MASK & (1u << 14)) == 0);
    assert((TCC_ARM_THUMB1_LOW_REG_MASK & (1u << 15)) == 0);
    return 0;
}
