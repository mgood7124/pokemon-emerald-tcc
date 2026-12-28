#ifndef TCC_MIPS_RETURN_H
#define TCC_MIPS_RETURN_H
#include "mips-codegen.h"

/* Move one word of an O32 integer return value into v0 (word 0) or
 * v1 (word 1). This is register placement only; callers handle types. */
int tcc_mips_emit_o32_return_word(TCCMipsCodeBuffer *buffer,
                                  unsigned source_register,
                                  unsigned word_index);
#endif
