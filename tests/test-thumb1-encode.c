#include <assert.h>
#include <stdint.h>
#include "../vendor/tcc/libtcc/src/thumb1-encode.h"

int main(void)
{
    uint16_t op;
    assert(thumb1_mov_imm(&op, 0, 42) && op == 0x202a);
    assert(thumb1_add_imm(&op, 7, 255) && op == 0x37ff);
    assert(thumb1_sub_imm(&op, 1, 3) && op == 0x3903);
    assert(thumb1_alu_reg(&op, 1, 2, 3) && op == 0x405a);
    assert(thumb1_bx(&op, 14) && op == 0x4770);
    assert(thumb1_push(&op, 0x000f, 1) && op == 0xb50f);
    assert(thumb1_pop(&op, 0x000f, 1) && op == 0xbd0f);
    assert(thumb1_branch(&op, -4) && op == 0xe7fe);
    assert(thumb1_ldr_str_imm(&op, 1, 0, 1, 124, 4) && op == 0x6fc8);
    assert(!thumb1_mov_imm(&op, 8, 0));
    assert(!thumb1_branch(&op, 3));
    assert(!thumb1_branch(&op, 2048));
    assert(!thumb1_ldr_str_imm(&op, 1, 0, 1, 3, 4));
    return 0;
}
