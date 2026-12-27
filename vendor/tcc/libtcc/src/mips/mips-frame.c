#include "mips-frame.h"

#define MIPS_SP 29u
#define MIPS_FP 30u
#define MIPS_RA 31u
#define MIPS_O32_MIN_FRAME 16u
#define MIPS_MAX_FRAME 32760u

static int valid_frame(const TCCMipsCodeBuffer *buffer, unsigned frame_size)
{
    return buffer != 0 && buffer->data != 0 &&
           frame_size >= MIPS_O32_MIN_FRAME &&
           frame_size <= MIPS_MAX_FRAME && (frame_size & 7u) == 0 &&
           (buffer->offset & 3u) == 0 &&
           buffer->offset <= buffer->capacity &&
           buffer->capacity - buffer->offset >= 4;
}

int tcc_mips_emit_o32_prologue(TCCMipsCodeBuffer *buffer,
                               unsigned frame_size,
                               int save_fp, int save_ra)
{
    size_t start;
    if (!valid_frame(buffer, frame_size) ||
        buffer->capacity - buffer->offset <
            4u + (save_fp ? 8u : 0u) + (save_ra ? 4u : 0u))
        return 0;
    start = buffer->offset;
    if (!tcc_mips_emit_addiu(buffer, MIPS_SP, MIPS_SP,
                             -(int32_t)frame_size) ||
        (save_fp && !tcc_mips_emit_sw(buffer, MIPS_FP, MIPS_SP,
                                      (int32_t)frame_size - 8)) ||
        (save_ra && !tcc_mips_emit_sw(buffer, MIPS_RA, MIPS_SP,
                                      (int32_t)frame_size - 4)) ||
        (save_fp && !tcc_mips_emit_addu(buffer, MIPS_FP, MIPS_SP, 0))) {
        buffer->offset = start;
        return 0;
    }
    return 1;
}

int tcc_mips_emit_o32_epilogue(TCCMipsCodeBuffer *buffer,
                               unsigned frame_size,
                               int restore_fp, int restore_ra)
{
    size_t start;
    if (!valid_frame(buffer, frame_size) ||
        buffer->capacity - buffer->offset <
            12u + (restore_fp ? 4u : 0u) + (restore_ra ? 4u : 0u))
        return 0;
    start = buffer->offset;
    if ((restore_fp && !tcc_mips_emit_lw(buffer, MIPS_FP, MIPS_SP,
                                        (int32_t)frame_size - 8)) ||
        (restore_ra && !tcc_mips_emit_lw(buffer, MIPS_RA, MIPS_SP,
                                        (int32_t)frame_size - 4)) ||
        !tcc_mips_emit_addiu(buffer, MIPS_SP, MIPS_SP,
                             (int32_t)frame_size) ||
        !tcc_mips_emit_jr(buffer, MIPS_RA) ||
        !tcc_mips_emit_nop(buffer)) {
        buffer->offset = start;
        return 0;
    }
    return 1;
}
