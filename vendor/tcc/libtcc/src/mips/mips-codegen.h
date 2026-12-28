#ifndef TCC_MIPS_CODEGEN_H
#define TCC_MIPS_CODEGEN_H

#include <stddef.h>
#include <stdint.h>

/* Small, checked Allegrex/MIPS32 integer instruction emitter.
 * Registers use the architectural 0..31 numbering. Offsets are byte offsets.
 */
typedef struct {
    uint8_t *data;
    size_t capacity;
    size_t offset;
} TCCMipsCodeBuffer;

int tcc_mips_code_init(TCCMipsCodeBuffer *buffer, uint8_t *data,
                       size_t capacity);
int tcc_mips_emit_nop(TCCMipsCodeBuffer *buffer);
int tcc_mips_emit_addu(TCCMipsCodeBuffer *buffer, unsigned rd,
                       unsigned rs, unsigned rt);
int tcc_mips_emit_subu(TCCMipsCodeBuffer *buffer, unsigned rd,
                       unsigned rs, unsigned rt);
int tcc_mips_emit_logic(TCCMipsCodeBuffer *buffer, unsigned funct,
                        unsigned rd, unsigned rs, unsigned rt);
int tcc_mips_emit_slt(TCCMipsCodeBuffer *buffer, unsigned rd,
                      unsigned rs, unsigned rt, int is_unsigned);
int tcc_mips_emit_addiu(TCCMipsCodeBuffer *buffer, unsigned rt,
                        unsigned rs, int32_t immediate);
int tcc_mips_emit_ori(TCCMipsCodeBuffer *buffer, unsigned rt,
                      unsigned rs, uint32_t immediate);
int tcc_mips_emit_lui(TCCMipsCodeBuffer *buffer, unsigned rt,
                      uint32_t immediate);
int tcc_mips_emit_lw(TCCMipsCodeBuffer *buffer, unsigned rt,
                     unsigned base, int32_t offset);
int tcc_mips_emit_sw(TCCMipsCodeBuffer *buffer, unsigned rt,
                     unsigned base, int32_t offset);
int tcc_mips_emit_beq(TCCMipsCodeBuffer *buffer, unsigned rs, unsigned rt,
                      size_t target_offset);
int tcc_mips_emit_bne(TCCMipsCodeBuffer *buffer, unsigned rs, unsigned rt,
                      size_t target_offset);
int tcc_mips_emit_j(TCCMipsCodeBuffer *buffer, uint32_t pc,
                    uint32_t target, int link);
int tcc_mips_emit_jr(TCCMipsCodeBuffer *buffer, unsigned rs);
int tcc_mips_emit_jalr(TCCMipsCodeBuffer *buffer, unsigned rd, unsigned rs);

#endif
