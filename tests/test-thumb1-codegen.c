#include <assert.h>
#include <stdint.h>
#include <string.h>
#include "../vendor/tcc/libtcc/src/thumb1-codegen.h"

int main(void)
{
    uint8_t code[8];
    const uint8_t return_42[] = { 0x2a, 0x20, 0x70, 0x47 };
    const uint8_t return_r3[] = { 0x18, 0x00, 0x70, 0x47 };
    const uint8_t return_r0[] = { 0x70, 0x47 };
    const uint8_t return_sum_args[] = { 0x08, 0x18, 0x70, 0x47 };
    const uint8_t return_sub_args[] = { 0x08, 0x1a, 0x70, 0x47 };
    const uint8_t return_sum[] = {
        0x05, 0x20, /* mov r0, #5 */
        0x07, 0x30, /* add r0, #7 */
        0x70, 0x47  /* bx lr */
    };

    memset(code, 0xcc, sizeof(code));
    assert(thumb1_codegen_return_imm8(code, sizeof(code), 42) == 4);
    assert(memcmp(code, return_42, sizeof(return_42)) == 0);
    assert(thumb1_codegen_return_imm8(code, 3, 42) == 0);
    assert(thumb1_codegen_return_imm8(code, sizeof(code), 256) == 0);

    assert(thumb1_codegen_return_reg(code, sizeof(code), 3) == 4);
    assert(memcmp(code, return_r3, sizeof(return_r3)) == 0);
    assert(thumb1_codegen_return_reg(code, sizeof(code), 0) == 2);
    assert(memcmp(code, return_r0, sizeof(return_r0)) == 0);
    assert(thumb1_codegen_return_reg(code, sizeof(code), 8) == 0);
    assert(thumb1_codegen_return_reg(code, 1, 0) == 0);

    assert(thumb1_codegen_return_sum_args(code, sizeof(code)) == 4);
    assert(memcmp(code, return_sum_args, sizeof(return_sum_args)) == 0);
    assert(thumb1_codegen_return_sum_args(code, 3) == 0);
    assert(thumb1_codegen_return_binary_args(code, sizeof(code), 1) == 4);
    assert(memcmp(code, return_sub_args, sizeof(return_sub_args)) == 0);
    assert(thumb1_codegen_return_binary_args(code, sizeof(code), 2) == 4);
    assert(code[0] == 0x08 && code[1] == 0x40);
    assert(thumb1_codegen_return_binary_args(code, sizeof(code), 6) == 4);
    assert(code[0] == 0x88 && code[1] == 0x43);
    assert(thumb1_codegen_return_binary_args(code, sizeof(code), 7) == 0);

    assert(thumb1_codegen_return_sum_imm8(code, sizeof(code), 5, 7) == 6);
    assert(memcmp(code, return_sum, sizeof(return_sum)) == 0);
    assert(thumb1_codegen_return_sum_imm8(code, 5, 5, 7) == 0);
    assert(thumb1_codegen_return_sum_imm8(code, sizeof(code), 256, 7) == 0);
    assert(thumb1_codegen_return_sum_imm8(code, sizeof(code), 5, 256) == 0);
    return 0;
}
