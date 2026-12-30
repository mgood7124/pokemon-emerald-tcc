#include <assert.h>
#include <stdint.h>
#include <string.h>
#include "arm-emit.h"
int main(void)
{
    uint8_t bytes[8] = {0};
    size_t offset = 0;
    assert(arm_emit_u16(bytes, sizeof(bytes), &offset, 0x1234));
    assert(offset == 2 && bytes[0] == 0x34 && bytes[1] == 0x12);
    assert(arm_emit_u32(bytes, sizeof(bytes), &offset, 0x89abcdefu));
    assert(offset == 6);
    assert(bytes[2] == 0xef && bytes[3] == 0xcd);
    assert(bytes[4] == 0xab && bytes[5] == 0x89);
    assert(!arm_emit_u32(bytes, sizeof(bytes), &offset, 0));
    assert(offset == 6);
    assert(!arm_emit_u16(bytes, sizeof(bytes), 0, 0));
    assert(arm_emit_u16(bytes, sizeof(bytes), &offset, 0x5678));
    assert(offset == 8 && bytes[6] == 0x78 && bytes[7] == 0x56);
    assert(!arm_emit_u16(bytes, sizeof(bytes), &offset, 0));
    assert(offset == 8);
    return 0;
}
