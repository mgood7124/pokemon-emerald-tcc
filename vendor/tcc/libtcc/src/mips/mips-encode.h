/* Minimal MIPS32/Allegrex instruction encoders.
 * This is an isolated backend foundation, not yet wired into libtcc codegen.
 * All emitted instruction words are serialized little-endian for PSP ELF.
 */
#ifndef TCC_MIPS_ENCODE_H
#define TCC_MIPS_ENCODE_H
#include <stddef.h>
#include <stdint.h>

int tcc_mips_r(uint32_t *out, unsigned op, unsigned rs, unsigned rt,
               unsigned rd, unsigned sa, unsigned funct);
int tcc_mips_i_signed(uint32_t *out, unsigned op, unsigned rs, unsigned rt,
                      int32_t imm);
int tcc_mips_i_unsigned(uint32_t *out, unsigned op, unsigned rs, unsigned rt,
                        uint32_t imm);
int tcc_mips_j(uint32_t *out, unsigned op, uint32_t pc, uint32_t target);
int tcc_mips_emit_le32(uint8_t *dst, size_t capacity, size_t offset,
                       uint32_t instruction);
#endif
