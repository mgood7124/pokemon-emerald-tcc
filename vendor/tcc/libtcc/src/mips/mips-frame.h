#ifndef TCC_MIPS_FRAME_H
#define TCC_MIPS_FRAME_H

#include "mips-codegen.h"

/* Simplified non-PIC O32 integer frame helpers.
 * Frames reserve the mandatory 16-byte argument home area.
 * Saved $fp and $ra occupy frame_size-8 and frame_size-4 respectively.
 */
int tcc_mips_emit_o32_prologue(TCCMipsCodeBuffer *buffer,
                               unsigned frame_size,
                               int save_fp, int save_ra);
int tcc_mips_emit_o32_epilogue(TCCMipsCodeBuffer *buffer,
                               unsigned frame_size,
                               int restore_fp, int restore_ra);

#endif
