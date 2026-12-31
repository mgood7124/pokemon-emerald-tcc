#include <assert.h>
#include <stdint.h>
#include "arm-emit.h"

int main(void)
{
    uint8_t bytes[12] = {0};
    size_t offset = 0;
    ArmEmitStream stream;

    assert(arm_emit_stream_init(&stream, bytes, sizeof(bytes), 0,
                                ARM_EMIT_MODE_THUMB1));
    assert(arm_emit_stream_u16(&stream, 0x1234));
    assert(stream.offset == 2 && bytes[0] == 0x34 && bytes[1] == 0x12);
    assert(!arm_emit_stream_u32(&stream, 0x89abcdefu));
    assert(stream.offset == 2);
    assert(arm_emit_stream_patch16(&stream, 0, 0xabcd));
    assert(bytes[0] == 0xcd && bytes[1] == 0xab);
    assert(!arm_emit_stream_patch16(&stream, 1, 0));
    assert(!arm_emit_stream_patch16(&stream, 2, 0));

    /* Prologue/epilogue slots can be reserved as NOPs and patched later. */
    {
        size_t slot;
        const uint16_t frame[] = { 0xb580u, 0xbd80u };
        assert(arm_emit_stream_reserve_thumb_nops(&stream, 3, &slot));
        assert(slot == 2 && stream.offset == 8);
        assert(bytes[2] == 0xc0 && bytes[3] == 0x46);
        assert(bytes[6] == 0xc0 && bytes[7] == 0x46);
        assert(arm_emit_stream_patch_thumb(&stream, slot, frame, 2));
        assert(bytes[2] == 0x80 && bytes[3] == 0xb5);
        assert(bytes[4] == 0x80 && bytes[5] == 0xbd);
        assert(bytes[6] == 0xc0 && bytes[7] == 0x46);
        assert(!arm_emit_stream_patch_thumb(&stream, slot + 4, frame, 2));
        assert(bytes[6] == 0xc0 && bytes[7] == 0x46);
        assert(!arm_emit_stream_reserve_thumb_nops(&stream, 3, &slot));
    }

    assert(arm_emit_stream_init(&stream, bytes, sizeof(bytes), 4,
                                ARM_EMIT_MODE_ARM));
    assert(arm_emit_stream_u32(&stream, 0x89abcdefu));
    assert(stream.offset == 8);
    assert(bytes[4] == 0xef && bytes[5] == 0xcd);
    assert(bytes[6] == 0xab && bytes[7] == 0x89);
    assert(!arm_emit_stream_u16(&stream, 0x5678));
    assert(!arm_emit_stream_patch32(&stream, 2, 0));
    assert(arm_emit_stream_patch32(&stream, 4, 0x10203040u));
    assert(bytes[4] == 0x40 && bytes[5] == 0x30);
    assert(bytes[6] == 0x20 && bytes[7] == 0x10);
    assert(!arm_emit_stream_patch32(&stream, 8, 0));
    assert(!arm_emit_stream_init(&stream, bytes, sizeof(bytes), 2,
                                 ARM_EMIT_MODE_ARM));
    assert(!arm_emit_stream_init(&stream, bytes, sizeof(bytes), 1,
                                 ARM_EMIT_MODE_THUMB1));

    assert(arm_emit_u16(bytes, sizeof(bytes), &offset, 0x5678));
    assert(offset == 2 && bytes[0] == 0x78 && bytes[1] == 0x56);
    assert(arm_emit_u32(bytes, sizeof(bytes), &offset, 0x01020304u));
    assert(offset == 6 && bytes[2] == 0x04 && bytes[5] == 0x01);
    assert(!arm_emit_u32(bytes, sizeof(bytes), &offset, 0));
    assert(offset == 6);
    return 0;
}
