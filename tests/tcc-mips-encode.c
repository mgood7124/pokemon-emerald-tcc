#include <assert.h>
#include <stdint.h>
#include "mips-encode.h"

int main(void)
{
    uint32_t w;
    uint8_t bytes[4] = {0, 0, 0, 0};

    /* addu $v0,$a0,$a1 ; addiu $sp,$sp,-16 ; ori $t0,$zero,0x1234 */
    assert(tcc_mips_r(&w, 0, 4, 5, 2, 0, 0x21) && w == 0x00851021u);
    assert(tcc_mips_i_signed(&w, 9, 29, 29, -16) && w == 0x27bdfff0u);
    assert(tcc_mips_i_unsigned(&w, 13, 0, 8, 0x1234) && w == 0x34081234u);
    assert(tcc_mips_j(&w, 3, 0x08800000u, 0x08801000u) && w == 0x0e200400u);
    assert(!tcc_mips_j(&w, 2, 0x08800000u, 0x18801000u));
    assert(!tcc_mips_i_signed(&w, 9, 29, 29, 32768));
    assert(!tcc_mips_i_unsigned(&w, 13, 0, 8, 0x10000));
    assert(!tcc_mips_r(&w, 0, 32, 0, 0, 0, 0x21));
    assert(tcc_mips_emit_le32(bytes, sizeof bytes, 0, 0x27bdfff0u));
    assert(bytes[0] == 0xf0 && bytes[1] == 0xff &&
           bytes[2] == 0xbd && bytes[3] == 0x27);
    assert(!tcc_mips_emit_le32(bytes, sizeof bytes, 1, 0));
    return 0;
}
