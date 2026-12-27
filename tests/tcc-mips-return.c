#include "mips-return.h"
#include <assert.h>
#include <stdint.h>
#include <stdio.h>

static uint32_t word_at(const uint8_t *p)
{
    return (uint32_t)p[0] | ((uint32_t)p[1] << 8) |
           ((uint32_t)p[2] << 16) | ((uint32_t)p[3] << 24);
}
int main(void)
{
    uint8_t bytes[8] = {0};
    TCCMipsCodeBuffer b;
    assert(tcc_mips_code_init(&b, bytes, sizeof(bytes)));
    assert(tcc_mips_emit_o32_return_word(&b, 8, 0));
    assert(word_at(bytes) == 0x01001021u); /* addu v0,t0,zero */
    assert(tcc_mips_emit_o32_return_word(&b, 9, 1));
    assert(word_at(bytes + 4) == 0x01201821u); /* addu v1,t1,zero */
    assert(tcc_mips_emit_o32_return_word(&b, 2, 0));
    assert(b.offset == 8);
    assert(!tcc_mips_emit_o32_return_word(&b, 0, 0));
    assert(!tcc_mips_emit_o32_return_word(&b, 8, 2));
    puts("MIPS O32 return tests passed");
    return 0;
}
