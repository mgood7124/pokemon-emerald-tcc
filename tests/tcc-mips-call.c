#include "mips-call.h"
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
    uint8_t bytes[128];
    TCCMipsCodeBuffer b;
    const unsigned args[] = {8, 9, 10, 11, 12, 13};
    const unsigned bad[] = {8, 4};
    memset(bytes, 0, sizeof(bytes));
    assert(tcc_mips_code_init(&b, bytes, sizeof(bytes)));
    assert(tcc_mips_emit_o32_call(&b, args, 6));
    assert(b.offset == 32);
    assert(word_at(bytes, 0) == 0xafac0010u); /* placeholder */
    return 0;
}
