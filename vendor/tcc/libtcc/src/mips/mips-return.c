#include "mips-return.h"
#include "mips-abi.h"

int tcc_mips_emit_o32_return_word(TCCMipsCodeBuffer *buffer,
                                  unsigned source_register,
                                  unsigned word_index)
{
    unsigned destination;
    if (buffer == 0 || buffer->data == 0 ||
        source_register > 31 || source_register == TCC_MIPS_REG_ZERO ||
        word_index > 1)
        return 0;
    destination = word_index == 0 ? TCC_MIPS_REG_V0 : TCC_MIPS_REG_V1;
    if (source_register == destination)
        return 1;
    return tcc_mips_emit_addu(buffer, destination, source_register,
                              TCC_MIPS_REG_ZERO);
}
