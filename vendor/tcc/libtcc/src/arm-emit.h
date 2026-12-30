/*
 * Shared little-endian instruction stream primitives for AArch32 emitters.
 * AArch64 has its own instruction encoding and must not use this interface.
 */
#ifndef TCC_ARM_EMIT_H
#define TCC_ARM_EMIT_H
#include <stddef.h>
#include <stdint.h>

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
