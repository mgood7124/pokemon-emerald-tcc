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
    const unsigned bad_target[] = {25};
    memset(bytes, 0, sizeof(bytes));
    assert(tcc_mips_code_init(&b, bytes, sizeof(bytes)));
    assert(tcc_mips_emit_o32_call(&b, args, 6));
    assert(b.offset == 32);
    assert(word_at(bytes, 0) == 0xafac0010u); /* sw t4,16(sp) */
    assert(word_at(bytes, 4) == 0xafad0014u); /* sw t5,20(sp) */
    assert(word_at(bytes, 8) == 0x01002021u); /* addu a0,t0,zero */
    assert(word_at(bytes, 12) == 0x01202821u); /* addu a1,t1,zero */
    assert(word_at(bytes, 16) == 0x01403021u); /* addu a2,t2,zero */
    assert(word_at(bytes, 20) == 0x01603821u); /* addu a3,t3,zero */
    assert(word_at(bytes, 24) == 0x0320f809u); /* jalr ra,t9 */
    assert(word_at(bytes, 28) == 0);           /* delay slot */

    assert(tcc_mips_code_init(&b, bytes, sizeof(bytes)));
    assert(tcc_mips_emit_o32_call(&b, 0, 0));
    assert(b.offset == 8);
    assert(word_at(bytes, 0) == 0x0320f809u);
    assert(word_at(bytes, 4) == 0);

    assert(tcc_mips_code_init(&b, bytes, sizeof(bytes)));
    assert(!tcc_mips_emit_o32_call(&b, bad, 2));
    assert(b.offset == 0);
    assert(!tcc_mips_emit_o32_call(&b, bad_target, 1));
    assert(b.offset == 0);
    assert(tcc_mips_code_init(&b, bytes, 28));
    assert(!tcc_mips_emit_o32_call(&b, args, 6));
    assert(b.offset == 0);
    assert(tcc_mips_code_init(&b, bytes, sizeof(bytes)));
    assert(!tcc_mips_emit_o32_call(&b, 0, 1));
    assert(b.offset == 0);
    puts("MIPS O32 call tests passed");
    return 0;
}
