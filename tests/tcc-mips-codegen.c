#include <assert.h>
#include <stdint.h>
#include "mips-codegen.h"

static uint32_t word_at(const uint8_t *p)
{
    return (uint32_t)p[0] | ((uint32_t)p[1] << 8) |
           ((uint32_t)p[2] << 16) | ((uint32_t)p[3] << 24);
}

int main(void)
{
    uint8_t bytes[64] = {0};
    TCCMipsCodeBuffer b;
    assert(tcc_mips_code_init(&b, bytes, sizeof(bytes)));
    assert(tcc_mips_emit_addu(&b, 2, 4, 5));
    assert(word_at(bytes) == 0x00851021u);
    assert(tcc_mips_emit_addiu(&b, 29, 29, -16));
    assert(word_at(bytes + 4) == 0x27bdfff0u);
    assert(tcc_mips_emit_lw(&b, 8, 29, 12));
    assert(word_at(bytes + 8) == 0x8fa8000cu);
    assert(tcc_mips_emit_sw(&b, 8, 29, 12));
    assert(word_at(bytes + 12) == 0xafa8000cu);
    assert(tcc_mips_emit_beq(&b, 2, 3, 28));
    assert(word_at(bytes + 16) == 0x10430002u);
    assert(tcc_mips_emit_bne(&b, 2, 3, 0));
    assert(word_at(bytes + 20) == 0x1443fffau);
    assert(tcc_mips_emit_jr(&b, 31));
    assert(word_at(bytes + 24) == 0x03e00008u);
    assert(tcc_mips_emit_jalr(&b, 31, 25));
    assert(word_at(bytes + 28) == 0x0320f809u);
    assert(tcc_mips_emit_nop(&b));
    assert(word_at(bytes + 32) == 0);
    assert(b.offset == 36);

    {
        size_t old = b.offset;
        assert(!tcc_mips_emit_addiu(&b, 2, 3, 32768));
        assert(!tcc_mips_emit_lui(&b, 2, 0x10000));
        assert(!tcc_mips_emit_addu(&b, 32, 1, 2));
        assert(!tcc_mips_emit_beq(&b, 1, 2, 3));
        assert(!tcc_mips_emit_beq(&b, 1, 2, 200000));
        assert(b.offset == old);
    }
    {
        uint8_t tiny[4];
        TCCMipsCodeBuffer t;
        assert(tcc_mips_code_init(&t, tiny, sizeof(tiny)));
        assert(tcc_mips_emit_nop(&t));
        assert(!tcc_mips_emit_nop(&t));
        assert(t.offset == 4);
    }
    assert(!tcc_mips_code_init(0, bytes, sizeof(bytes)));
    return 0;
}
