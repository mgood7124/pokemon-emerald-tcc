/*
 * Shared little-endian instruction streams for AArch32 emitters.
 * ARM and Thumb-1 have different instruction widths and patch alignment.
 * AArch64 has a separate instruction encoding and does not use this API.
 */
#ifndef TCC_ARM_EMIT_H
#define TCC_ARM_EMIT_H
#include <stddef.h>
#include <stdint.h>

typedef enum ArmEmitMode {
    ARM_EMIT_MODE_ARM = 4,
    ARM_EMIT_MODE_THUMB1 = 2
} ArmEmitMode;

typedef struct ArmEmitStream {
    uint8_t *data;
    size_t capacity;
    size_t offset;
    ArmEmitMode mode;
} ArmEmitStream;

static inline int arm_emit_stream_init(ArmEmitStream *stream, uint8_t *data,
                                       size_t capacity, size_t offset,
                                       ArmEmitMode mode)
{
    if (!stream || !data || offset > capacity ||
        (mode != ARM_EMIT_MODE_ARM && mode != ARM_EMIT_MODE_THUMB1) ||
        offset % (size_t)mode)
        return 0;
    stream->data = data;
    stream->capacity = capacity;
    stream->offset = offset;
    stream->mode = mode;
    return 1;
}

static inline int arm_emit_stream_u16(ArmEmitStream *stream,
                                      uint16_t instruction)
{
    size_t at;
    if (!stream || stream->mode != ARM_EMIT_MODE_THUMB1 ||
        stream->offset > stream->capacity ||
        stream->capacity - stream->offset < 2)
        return 0;
    at = stream->offset;
    stream->data[at] = (uint8_t)instruction;
    stream->data[at + 1] = (uint8_t)(instruction >> 8);
    stream->offset = at + 2;
    return 1;
}

static inline int arm_emit_stream_u32(ArmEmitStream *stream,
                                      uint32_t instruction)
{
    size_t at;
    if (!stream || stream->mode != ARM_EMIT_MODE_ARM ||
        stream->offset > stream->capacity ||
        stream->capacity - stream->offset < 4)
        return 0;
    at = stream->offset;
    stream->data[at] = (uint8_t)instruction;
    stream->data[at + 1] = (uint8_t)(instruction >> 8);
    stream->data[at + 2] = (uint8_t)(instruction >> 16);
    stream->data[at + 3] = (uint8_t)(instruction >> 24);
    stream->offset = at + 4;
    return 1;
}

static inline int arm_emit_stream_patch16(ArmEmitStream *stream, size_t at,
                                          uint16_t instruction)
{
    if (!stream || stream->mode != ARM_EMIT_MODE_THUMB1 ||
        (at & 1u) || at > stream->offset || stream->offset - at < 2)
        return 0;
    stream->data[at] = (uint8_t)instruction;
    stream->data[at + 1] = (uint8_t)(instruction >> 8);
    return 1;
}

static inline int arm_emit_stream_patch32(ArmEmitStream *stream, size_t at,
                                          uint32_t instruction)
{
    if (!stream || stream->mode != ARM_EMIT_MODE_ARM ||
        (at & 3u) || at > stream->offset || stream->offset - at < 4)
        return 0;
    stream->data[at] = (uint8_t)instruction;
    stream->data[at + 1] = (uint8_t)(instruction >> 8);
    stream->data[at + 2] = (uint8_t)(instruction >> 16);
    stream->data[at + 3] = (uint8_t)(instruction >> 24);
    return 1;
}

/* Legacy width-only primitives retain their original unaligned-offset
   contract. Backend code should use ArmEmitStream for mode/alignment checks. */
static inline int arm_emit_u16(uint8_t *data, size_t capacity,
                               size_t *offset, uint16_t instruction)
{
    size_t at;
    if (!data || !offset || *offset > capacity || capacity - *offset < 2)
        return 0;
    at = *offset;
    data[at] = (uint8_t)instruction;
    data[at + 1] = (uint8_t)(instruction >> 8);
    *offset = at + 2;
    return 1;
}

static inline int arm_emit_u32(uint8_t *data, size_t capacity,
                               size_t *offset, uint32_t instruction)
{
    size_t at;
    if (!data || !offset || *offset > capacity || capacity - *offset < 4)
        return 0;
    at = *offset;
    data[at] = (uint8_t)instruction;
    data[at + 1] = (uint8_t)(instruction >> 8);
    data[at + 2] = (uint8_t)(instruction >> 16);
    data[at + 3] = (uint8_t)(instruction >> 24);
    *offset = at + 4;
    return 1;
}
#endif
