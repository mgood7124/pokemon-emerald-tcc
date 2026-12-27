#ifndef TCC_MIPS_CALL_H
#define TCC_MIPS_CALL_H

#include "mips-codegen.h"
#include <stddef.h>

/* Emit a non-PIC O32 call. Each argument is a 32-bit word already held in
 * source_registers[i]. The caller must reserve stack argument space in its
 * frame. To keep lowering fast and deterministic, source registers may not
 * alias a0-a3; this avoids parallel-move scheduling and clobber hazards.
 * Arguments 0..3 are copied to a0..a3; later arguments are stored at
 * caller-SP+16, +20, ... . Calls use jalr ra,t9 and a delay-slot NOP.
 */
int tcc_mips_emit_o32_call(TCCMipsCodeBuffer *buffer,
                           const unsigned *source_registers,
                           size_t argument_count);

#endif
