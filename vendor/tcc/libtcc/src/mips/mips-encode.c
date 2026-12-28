#include "mips-encode.h"

static int reg_ok(unsigned r) { return r < 32; }
static int op_ok(unsigned op) { return op < 64; }

int tcc_mips_r(uint32_t *out, unsigned op, unsigned rs, unsigned rt,
               unsigned rd, unsigned sa, unsigned funct)
{
    if (!out || op != 0 || !reg_ok(rs) || !reg_ok(rt) || !reg_ok(rd)
        || sa >= 32 || funct >= 64)
        return 0;
    *out = ((uint32_t)rs << 21) | ((uint32_t)rt << 16)
         | ((uint32_t)rd << 11) | ((uint32_t)sa << 6) | (uint32_t)funct;
    return 1;
}

int tcc_mips_i_signed(uint32_t *out, unsigned op, unsigned rs, unsigned rt,
                      int32_t imm)
{
    if (!out || !op_ok(op) || op == 0 || !reg_ok(rs) || !reg_ok(rt)
        || imm < -32768 || imm > 32767)
        return 0;
    *out = ((uint32_t)op << 26) | ((uint32_t)rs << 21)
         | ((uint32_t)rt << 16) | ((uint32_t)imm & 0xffffu);
    return 1;
}

int tcc_mips_i_unsigned(uint32_t *out, unsigned op, unsigned rs, unsigned rt,
                        uint32_t imm)
{
    if (!out || !op_ok(op) || op == 0 || !reg_ok(rs) || !reg_ok(rt)
        || imm > 0xffffu)
        return 0;
    *out = ((uint32_t)op << 26) | ((uint32_t)rs << 21)
         | ((uint32_t)rt << 16) | imm;
    return 1;
}

int tcc_mips_j(uint32_t *out, unsigned op, uint32_t pc, uint32_t target)
{
    if (!out || (op != 2 && op != 3) || (target & 3u)
        || ((pc + 4u) & 0xf0000000u) != (target & 0xf0000000u))
        return 0;
    *out = ((uint32_t)op << 26) | ((target >> 2) & 0x03ffffffu);
    return 1;
}

int tcc_mips_emit_le32(uint8_t *dst, size_t capacity, size_t offset,
                       uint32_t instruction)
{
    if (!dst || offset > capacity || capacity - offset < 4)
        return 0;
    dst[offset] = (uint8_t)instruction;
    dst[offset + 1] = (uint8_t)(instruction >> 8);
    dst[offset + 2] = (uint8_t)(instruction >> 16);
    dst[offset + 3] = (uint8_t)(instruction >> 24);
    return 1;
}
