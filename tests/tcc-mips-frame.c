#include "mips-frame.h"
#include <assert.h>
#include <stdint.h>
#include <stdio.h>
#include <string.h>

static uint32_t word_at(const uint8_t *p, size_t offset)
{
    return (uint32_t)p[offset] | ((uint32_t)p[offset + 1] << 8) |
           ((uint32_t)p[offset + 2] << 16) | ((uint32_t)p[offset + 3] << 24);
}

int main(void)
{
    uint8_t bytes[64];
    TCCMipsCodeBuffer b;
    memset(bytes, 0, sizeof(bytes));
    assert(tcc_mips_code_init(&b, bytes, sizeof(bytes)));
    assert(tcc_mips_emit_o32_prologue(&b, 32, 1, 1));
    assert(b.offset == 16);
    assert(word_at(bytes, 0) == 0x27bdffe0u); /* addiu sp,sp,-32 */
    assert(word_at(bytes, 4) == 0xafbe0018u); /* sw fp,24(sp) */
    assert(word_at(bytes, 8) == 0xafbf001cu); /* sw ra,28(sp) */
    assert(word_at(bytes, 12) == 0x03a0f021u); /* addu fp,sp,zero */
    assert(tcc_mips_emit_o32_epilogue(&b, 32, 1, 1));
    assert(b.offset == 40);
    assert(word_at(bytes, 16) == 0x8fbe0018u); /* lw fp,24(sp) */
    assert(word_at(bytes, 20) == 0x8fbf001cu); /* lw ra,28(sp) */
    assert(word_at(bytes, 24) == 0x27bd0020u); /* addiu sp,sp,32 */
    assert(word_at(bytes, 28) == 0x03e00008u); /* jr ra */
    assert(word_at(bytes, 32) == 0);           /* delay slot */

    assert(tcc_mips_code_init(&b, bytes, sizeof(bytes)));
    assert(!tcc_mips_emit_o32_prologue(&b, 15, 0, 0));
    assert(!tcc_mips_emit_o32_prologue(&b, 18, 0, 0));
    assert(!tcc_mips_emit_o32_prologue(&b, 32776, 0, 0));
    assert(b.offset == 0);

    assert(tcc_mips_code_init(&b, bytes, 8));
    assert(!tcc_mips_emit_o32_prologue(&b, 32, 1, 1));
    assert(b.offset == 0);
    assert(tcc_mips_code_init(&b, bytes, 12));
    assert(!tcc_mips_emit_o32_epilogue(&b, 32, 1, 1));
    assert(b.offset == 0);

    assert(tcc_mips_code_init(&b, bytes, sizeof(bytes)));
    assert(tcc_mips_emit_o32_prologue(&b, 16, 0, 0));
    assert(b.offset == 4);
    puts("MIPS O32 frame tests passed");
    return 0;
}
