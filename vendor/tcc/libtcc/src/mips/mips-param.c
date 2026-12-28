#include "mips-param.h"
#include "mips-abi.h"
#include <limits.h>

int tcc_mips_emit_o32_parameters(TCCMipsCodeBuffer *buffer,
                                 const unsigned *destination_registers,
                                 size_t parameter_count,
                                 uint32_t frame_size)
{
    size_t saved_offset;
    size_t i;
    if (buffer == 0 || buffer->data == 0 ||
        (parameter_count != 0 && destination_registers == 0) ||
        frame_size < TCC_MIPS_O32_ARG_HOME_BYTES ||
        (frame_size & (TCC_MIPS_O32_STACK_ALIGN - 1)) != 0 ||
        (buffer->offset & 3u) != 0)
        return 0;
    saved_offset = buffer->offset;
    for (i = 0; i < parameter_count; ++i) {
        unsigned dst = destination_registers[i];
        int ok;
        if (dst == TCC_MIPS_REG_ZERO || dst > 31) {
            buffer->offset = saved_offset;
            return 0;
        }
        if (i < TCC_MIPS_O32_ARG_REGS) {
            unsigned src = TCC_MIPS_REG_A0 + (unsigned)i;
            ok = dst == src || tcc_mips_emit_addu(buffer, dst, src,
                                                   TCC_MIPS_REG_ZERO);
        } else {
            uint64_t offset = (uint64_t)frame_size +
                TCC_MIPS_O32_ARG_HOME_BYTES +
                (uint64_t)(i - TCC_MIPS_O32_ARG_REGS) *
                    TCC_MIPS_O32_WORD_BYTES;
            ok = offset <= INT16_MAX &&
                 tcc_mips_emit_lw(buffer, dst, TCC_MIPS_REG_SP,
                                  (int32_t)offset);
        }
        if (!ok) {
            buffer->offset = saved_offset;
            return 0;
        }
    }
    return 1;
}
