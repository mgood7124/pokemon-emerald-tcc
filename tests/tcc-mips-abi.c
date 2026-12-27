#include <assert.h>
#include <stdint.h>
#include "mips-abi.h"

int main(void)
{
    unsigned reg;
    uint32_t offset, frame, outgoing;

    assert(tcc_mips_o32_arg_location(0, &reg, &offset));
    assert(reg == TCC_MIPS_REG_A0 && offset == 0);
    assert(tcc_mips_o32_arg_location(3, &reg, &offset));
    assert(reg == TCC_MIPS_REG_A3 && offset == 0);
    assert(tcc_mips_o32_arg_location(4, &reg, &offset));
    assert(reg == TCC_MIPS_REG_ZERO && offset == 16);
    assert(tcc_mips_o32_arg_location(5, &reg, &offset));
    assert(reg == TCC_MIPS_REG_ZERO && offset == 20);
    assert(!tcc_mips_o32_arg_location(4, 0, &offset));
    assert(!tcc_mips_o32_arg_location(4, &reg, 0));

    assert(tcc_mips_o32_outgoing_arg_bytes(0, &outgoing) && outgoing == 0);\n    assert(tcc_mips_o32_outgoing_arg_bytes(4, &outgoing) && outgoing == 0);\n    assert(tcc_mips_o32_outgoing_arg_bytes(6, &outgoing) && outgoing == 8);\n    assert(!tcc_mips_o32_outgoing_arg_bytes(UINT32_MAX, &outgoing));\n    assert(!tcc_mips_o32_outgoing_arg_bytes(5, 0));\n\n    assert(tcc_mips_o32_frame_size(0, 0, 0, &frame) && frame == 16);
    assert(tcc_mips_o32_frame_size(12, 13, 8, &frame) && frame == 56);
    assert(!tcc_mips_o32_frame_size(UINT32_MAX, 0, 0, &frame));
    assert(!tcc_mips_o32_frame_size(0, 0, 0, 0));
    return 0;
}
