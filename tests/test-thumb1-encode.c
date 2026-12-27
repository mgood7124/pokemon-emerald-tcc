#include <assert.h>
#include <stdint.h>
#include "../vendor/tcc/libtcc/src/thumb1-encode.h"

int main(void)
{
    uint16_t op;
    {
        uint16_t first, second;
        assert(thumb1_bl(&first, &second, 0) && first == 0xf000 && second == 0xf800);
        assert(thumb1_bl(&first, &second, -2) && first == 0xf7ff && second == 0xffff);
        assert(!thumb1_bl(&first, &second, 4194304));
        assert(!thumb1_bl(&first, &second, 3));
    }
    assert(thumb1_nop(&op) && op == 0x46c0);
    assert(thumb1_swi(&op, 0) && op == 0xdf00);
    assert(thumb1_swi(&op, 255) && op == 0xdfff);
    assert(!thumb1_swi(&op, 256));
    assert(thumb1_cond_branch(&op, 0, -4) && op == 0xd0fe);
    assert(thumb1_cond_branch(&op, 1, 254) && op == 0xd17f);
    assert(!thumb1_cond_branch(&op, 14, 0));
    assert(!thumb1_cond_branch(&op, 0, 256));
    assert(thumb1_add_sub_reg(&op, 0, 1, 2, 0, 0) && op == 0x1888);
    assert(thumb1_add_sub_reg(&op, 0, 1, 7, 1, 1) && op == 0x1fC8);
    assert(thumb1_shift_imm(&op, 0, 0, 1, 4) && op == 0x0108);
    assert(thumb1_shift_imm(&op, 1, 2, 3, 32) && op == 0x081a);
    assert(!thumb1_shift_imm(&op, 0, 0, 1, 32));
    assert(thumb1_cmp_imm(&op, 3, 255) && op == 0x2bff);
    assert(thumb1_hi_reg(&op, 2, 8, 14) && op == 0x46f0);
    assert(thumb1_hi_reg(&op, 0, 1, 2) && op == 0x4411);
    assert(thumb1_hi_reg(&op, 1, 3, 4) && op == 0x4523);
    assert(thumb1_ldr_literal(&op, 2, 1020) && op == 0x4aff);
    assert(thumb1_adr(&op, 7, 4) && op == 0xa701);
    assert(!thumb1_ldr_literal(&op, 8, 0));
    assert(!thumb1_adr(&op, 0, 2));
    assert(thumb1_mov_imm(&op, 0, 42) && op == 0x202a);
    assert(thumb1_add_imm(&op, 7, 255) && op == 0x37ff);
    assert(thumb1_sub_imm(&op, 1, 3) && op == 0x3903);
    assert(thumb1_alu_reg(&op, 1, 2, 3) && op == 0x405a);
    assert(thumb1_bx(&op, 14) && op == 0x4770);
    assert(thumb1_push(&op, 0x000f, 1) && op == 0xb50f);
    assert(thumb1_pop(&op, 0x000f, 1) && op == 0xbd0f);
    assert(thumb1_ldm_stm(&op, 0, 3, 0x0081) && op == 0xc381);
    assert(thumb1_ldm_stm(&op, 1, 7, 0x00ff) && op == 0xcfff);
    assert(!thumb1_ldm_stm(&op, 1, 8, 1));
    assert(!thumb1_ldm_stm(&op, 0, 0, 0));
    assert(!thumb1_ldm_stm(&op, 0, 0, 0x0100));
    assert(thumb1_branch(&op, -4) && op == 0xe7fe);
    assert(thumb1_ldr_str_imm(&op, 1, 0, 1, 124, 4) && op == 0x6fc8);
    assert(thumb1_add_sp(&op, 3, 1020) && op == 0xabff);
    assert(!thumb1_add_sp(&op, 8, 0));
    assert(!thumb1_add_sp(&op, 0, 2));
    assert(thumb1_adjust_sp(&op, 508, 1) && op == 0xb0ff);
    assert(thumb1_adjust_sp(&op, 4, 0) && op == 0xb001);
    assert(!thumb1_adjust_sp(&op, 512, 0));
    assert(!thumb1_adjust_sp(&op, 3, 1));
    assert(thumb1_ldr_str_sp(&op, 1, 7, 1020) && op == 0x9fff);
    assert(thumb1_ldr_str_sp(&op, 0, 0, 0) && op == 0x9000);
    assert(!thumb1_ldr_str_sp(&op, 1, 8, 0));
    assert(!thumb1_ldr_str_sp(&op, 0, 0, 2));
    assert(thumb1_ldr_str_reg(&op, 0, 1, 2, 3, 4, 0) && op == 0x50d1);
    assert(thumb1_ldr_str_reg(&op, 1, 1, 2, 3, 1, 1) && op == 0x56d1);
    assert(thumb1_ldr_str_reg(&op, 1, 1, 2, 3, 2, 1) && op == 0x5ed1);
    assert(!thumb1_ldr_str_reg(&op, 0, 1, 2, 3, 1, 1));
    assert(!thumb1_ldr_str_reg(&op, 1, 1, 2, 3, 4, 1));
    assert(!thumb1_mov_imm(&op, 8, 0));
    assert(!thumb1_branch(&op, 3));
    assert(!thumb1_branch(&op, 2048));
    assert(!thumb1_ldr_str_imm(&op, 1, 0, 1, 3, 4));
    return 0;
}
