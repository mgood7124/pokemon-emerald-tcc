#include "mips-abi.h"
#include <limits.h>

int tcc_mips_o32_arg_location(unsigned argument_index,
                              unsigned *register_number,
                              uint32_t *stack_offset)
{
    uint64_t offset;

    if (!register_number || !stack_offset)
        return 0;
    if (argument_index < TCC_MIPS_O32_ARG_REGS) {
        *register_number = TCC_MIPS_REG_A0 + argument_index;
        *stack_offset = 0;
        return 1;
    }

    offset = TCC_MIPS_O32_ARG_HOME_BYTES +
             (uint64_t)(argument_index - TCC_MIPS_O32_ARG_REGS) *
             TCC_MIPS_O32_WORD_BYTES;
    if (offset > UINT32_MAX)
        return 0;
    *register_number = TCC_MIPS_REG_ZERO;
    *stack_offset = (uint32_t)offset;
    return 1;
}

int tcc_mips_o32_outgoing_arg_bytes(unsigned argument_count,
                                    uint32_t *stack_bytes)
{
    uint64_t count;
    if (!stack_bytes)
        return 0;
    count = argument_count > TCC_MIPS_O32_ARG_REGS
          ? argument_count - TCC_MIPS_O32_ARG_REGS : 0;
    count *= TCC_MIPS_O32_WORD_BYTES;
    if (count > UINT32_MAX)
        return 0;
    *stack_bytes = (uint32_t)count;
    return 1;
}

int tcc_mips_o32_frame_size(uint32_t outgoing_stack_bytes,
                            uint32_t local_bytes,
                            uint32_t saved_register_bytes,
                            uint32_t *frame_size)
{
    uint64_t total;

    if (!frame_size)
        return 0;
    total = TCC_MIPS_O32_ARG_HOME_BYTES;
    total += outgoing_stack_bytes;
    total += local_bytes;
    total += saved_register_bytes;
    total = (total + TCC_MIPS_O32_STACK_ALIGN - 1) &
            ~((uint64_t)TCC_MIPS_O32_STACK_ALIGN - 1);
    if (total > UINT32_MAX)
        return 0;
    *frame_size = (uint32_t)total;
    return 1;
}
