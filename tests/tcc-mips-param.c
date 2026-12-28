#include "mips-param.h"
#include "mips-abi.h"
#include <assert.h>
#include <stdint.h>
#include <stdio.h>
#include <string.h>

static uint32_t word_at(const uint8_t *p, size_t n)
{
    return (uint32_t)p[n] | ((uint32_t)p[n + 1] << 8) |
           ((uint32_t)p[n + 2] << 16) | ((uint32_t)p[n + 3] << 24);
}

int main(void)
{
    uint8_t bytes[64];
    TCCMipsCodeBuffer b;
    const unsigned homes[] = {8, 9, 10, 11, 16, 17};
    const unsigned invalid[] = {8, 0};
    memset(bytes, 0, sizeof(bytes));
    assert(tcc_mips_code_init(&b, bytes, sizeof(bytes)));
    assert(tcc_mips_emit_o32_parameters(&b, homes, 6, 32));
    assert(b.offset == 24);
    assert(word_at(bytes, 0) == 0x00804021u); /* addu t0,a0,zero */
    assert(word_at(bytes, 4) == 0x00a04821u); /* addu t1,a1,zero */
    assert(word_at(bytes, 8) == 0x00c05021u); /* addu t2,a2,zero */
    assert(word_at(bytes, 12) == 0x00e05821u); /* addu t3,a3,zero */
    assert(word_at(bytes, 16) == 0x8fb00030u); /* lw s0,48(sp) */
    assert(word_at(bytes, 20) == 0x8fb10034u); /* lw s1,52(sp) */

    assert(tcc_mips_code_init(&b, bytes, sizeof(bytes)));
    assert(tcc_mips_emit_o32_parameters(&b, 0, 0, 16));
    assert(b.offset == 0);
    assert(tcc_mips_code_init(&b, bytes, sizeof(bytes)));
    assert(!tcc_mips_emit_o32_parameters(&b, invalid, 2, 16));
    assert(b.offset == 0);
    assert(!tcc_mips_emit_o32_parameters(&b, homes, 6, 0));
    assert(b.offset == 0);
    assert(tcc_mips_code_init(&b, bytes, 4));
    assert(!tcc_mips_emit_o32_parameters(&b, homes, 6, 32));
    assert(b.offset == 0);
    puts("MIPS O32 parameter tests passed");
    return 0;
}
