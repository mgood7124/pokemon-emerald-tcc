#include "mips-call.h"
#include "mips-abi.h"
#include <limits.h>

int tcc_mips_emit_o32_call(TCCMipsCodeBuffer *buffer,
                           const unsigned *source_registers,
                           size_t argument_count)
{
    size_t i, start, stack_count;
    size_t required;
    if (buffer == 0 || buffer->data == 0 ||
        (argument_count != 0 && source_registers == 0) ||
        (buffer->offset & 3u) != 0 || buffer->offset > buffer->capacity)
        return 0;

    stack_count = argument_count > TCC_MIPS_O32_ARG_REGS
                ? argument_count - TCC_MIPS_O32_ARG_REGS : 0;
    if (stack_count > ((size_t)INT16_MAX -
                       TCC_MIPS_O32_ARG_HOME_BYTES) /
                      TCC_MIPS_O32_WORD_BYTES + 1)
        return 0;
    required = (argument_count < TCC_MIPS_O32_ARG_REGS
              ? argument_count : TCC_MIPS_O32_ARG_REGS) * 4u;
    required += stack_count * 4u + 8u;
    if (required > buffer->capacity - buffer->offset)
        return 0;

    /* Validate all inputs before emitting anything. */
    for (i = 0; i < argument_count; ++i) {
        if (source_registers[i] > 31 ||
            ((source_registers[i] >= TCC_MIPS_REG_A0 &&
              source_registers[i] <= TCC_MIPS_REG_A3) ||
             source_registers[i] == TCC_MIPS_REG_T9))
            return 0;
    }

    start = buffer->offset;
    /* Spill stack arguments first so later register copies cannot destroy
       their source values. */
    for (i = TCC_MIPS_O32_ARG_REGS; i < argument_count; ++i) {
        int32_t offset = (int32_t)(TCC_MIPS_O32_ARG_HOME_BYTES +
            (i - TCC_MIPS_O32_ARG_REGS) * TCC_MIPS_O32_WORD_BYTES);
        if (!tcc_mips_emit_sw(buffer, source_registers[i],
                              TCC_MIPS_REG_SP, offset))
            goto fail;
    }
    for (i = 0; i < argument_count && i < TCC_MIPS_O32_ARG_REGS; ++i) {
        if (!tcc_mips_emit_addu(buffer, TCC_MIPS_REG_A0 + (unsigned)i,
                                source_registers[i], TCC_MIPS_REG_ZERO))
            goto fail;
    }
    if (!tcc_mips_emit_jalr(buffer, TCC_MIPS_REG_RA, TCC_MIPS_REG_T9) ||
        !tcc_mips_emit_nop(buffer))
        goto fail;
    return 1;

fail:
    buffer->offset = start;
    return 0;
}
