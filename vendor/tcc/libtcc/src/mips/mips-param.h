#ifndef TCC_MIPS_PARAM_H
#define TCC_MIPS_PARAM_H

#include "mips-codegen.h"
#include <stddef.h>
#include <stdint.h>

/* Lower word-sized O32 parameters after the function prologue has run.
 * destination_registers describes the backend's chosen homes for each
 * parameter. Stack parameters are loaded from entry-SP+16 onward; because
 * SP has moved by frame_size, their current offsets are frame_size+16+4*n.
 */
int tcc_mips_emit_o32_parameters(TCCMipsCodeBuffer *buffer,
                                 const unsigned *destination_registers,
                                 size_t parameter_count,
                                 uint32_t frame_size);

#endif
