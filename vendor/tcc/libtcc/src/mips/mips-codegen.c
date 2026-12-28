#include "mips-codegen.h"
#include "mips-encode.h"

static int emit_word(TCCMipsCodeBuffer *buffer, uint32_t word)
{
    if (buffer == 0 || buffer->data == 0 ||
        !tcc_mips_emit_le32(buffer->data, buffer->capacity,
                            buffer->offset, word))
        return 0;
    buffer->offset += 4;
    return 1;
}

static int encode_r(uint32_t *word, unsigned rd, unsigned rs,
                    unsigned rt, unsigned funct)
{
    return tcc_mips_r(word, 0, rs, rt, rd, 0, funct);
}

static int encode_i_signed(uint32_t *word, unsigned op, unsigned rt,
                           unsigned rs, int32_t immediate)
{
    return tcc_mips_i_signed(word, op, rs, rt, immediate);
}

int tcc_mips_code_init(TCCMipsCodeBuffer *buffer, uint8_t *data,
                       size_t capacity)
{
    if (buffer == 0 || (capacity != 0 && data == 0))
        return 0;
    buffer->data = data;
    buffer->capacity = capacity;
    buffer->offset = 0;
    return 1;
}

int tcc_mips_emit_nop(TCCMipsCodeBuffer *buffer)
{
    return emit_word(buffer, 0);
}

int tcc_mips_emit_addu(TCCMipsCodeBuffer *buffer, unsigned rd,
                       unsigned rs, unsigned rt)
{
    uint32_t word;
    return encode_r(&word, rd, rs, rt, 0x21) && emit_word(buffer, word);
}

int tcc_mips_emit_subu(TCCMipsCodeBuffer *buffer, unsigned rd,
                       unsigned rs, unsigned rt)
{
    uint32_t word;
    return encode_r(&word, rd, rs, rt, 0x23) && emit_word(buffer, word);
}

int tcc_mips_emit_logic(TCCMipsCodeBuffer *buffer, unsigned funct,
                        unsigned rd, unsigned rs, unsigned rt)
{
    uint32_t word;
    if (funct != 0x24 && funct != 0x25 && funct != 0x26)
        return 0;
    return encode_r(&word, rd, rs, rt, funct) && emit_word(buffer, word);
}

int tcc_mips_emit_slt(TCCMipsCodeBuffer *buffer, unsigned rd,
                      unsigned rs, unsigned rt, int is_unsigned)
{
    uint32_t word;
    return encode_r(&word, rd, rs, rt, is_unsigned ? 0x2b : 0x2a) &&
           emit_word(buffer, word);
}

int tcc_mips_emit_addiu(TCCMipsCodeBuffer *buffer, unsigned rt,
                        unsigned rs, int32_t immediate)
{
    uint32_t word;
    return encode_i_signed(&word, 0x09, rt, rs, immediate) &&
           emit_word(buffer, word);
}

int tcc_mips_emit_ori(TCCMipsCodeBuffer *buffer, unsigned rt,
                      unsigned rs, uint32_t immediate)
{
    uint32_t word;
    return tcc_mips_i_unsigned(&word, 0x0d, rs, rt, immediate) &&
           emit_word(buffer, word);
}

int tcc_mips_emit_lui(TCCMipsCodeBuffer *buffer, unsigned rt,
                      uint32_t immediate)
{
    uint32_t word;
    return tcc_mips_i_unsigned(&word, 0x0f, 0, rt, immediate) &&
           emit_word(buffer, word);
}

int tcc_mips_emit_lw(TCCMipsCodeBuffer *buffer, unsigned rt,
                     unsigned base, int32_t offset)
{
    uint32_t word;
    return encode_i_signed(&word, 0x23, rt, base, offset) &&
           emit_word(buffer, word);
}

int tcc_mips_emit_sw(TCCMipsCodeBuffer *buffer, unsigned rt,
                     unsigned base, int32_t offset)
{
    uint32_t word;
    return encode_i_signed(&word, 0x2b, rt, base, offset) &&
           emit_word(buffer, word);
}

static int emit_branch(TCCMipsCodeBuffer *buffer, unsigned op,
                       unsigned rs, unsigned rt, size_t target_offset)
{
    uint32_t word;
    int64_t displacement;
    size_t pc;
    if (buffer == 0 || (buffer->offset & 3u) != 0 ||
        target_offset > (size_t)INT32_MAX || buffer->offset > (size_t)INT32_MAX)
        return 0;
    pc = buffer->offset;
    displacement = (int64_t)target_offset - ((int64_t)pc + 4);
    if ((displacement & 3) != 0)
        return 0;
    displacement /= 4;
    if (displacement < -32768 || displacement > 32767)
        return 0;
    if (!tcc_mips_i_signed(&word, op, rs, rt, (int32_t)displacement))
        return 0;
    return emit_word(buffer, word);
}

int tcc_mips_emit_beq(TCCMipsCodeBuffer *buffer, unsigned rs, unsigned rt,
                      size_t target_offset)
{
    return emit_branch(buffer, 0x04, rs, rt, target_offset);
}

int tcc_mips_emit_bne(TCCMipsCodeBuffer *buffer, unsigned rs, unsigned rt,
                      size_t target_offset)
{
    return emit_branch(buffer, 0x05, rs, rt, target_offset);
}

int tcc_mips_emit_j(TCCMipsCodeBuffer *buffer, uint32_t pc,
                    uint32_t target, int link)
{
    uint32_t word;
    if (buffer == 0 || (buffer->offset & 3u) != 0 ||
        !tcc_mips_j(&word, link ? 3u : 2u, pc, target))
        return 0;
    return emit_word(buffer, word);
}

int tcc_mips_emit_jr(TCCMipsCodeBuffer *buffer, unsigned rs)
{
    uint32_t word;
    return encode_r(&word, 0, rs, 0, 0x08) && emit_word(buffer, word);
}

int tcc_mips_emit_jalr(TCCMipsCodeBuffer *buffer, unsigned rd, unsigned rs)
{
    uint32_t word;
    return tcc_mips_r(&word, 0, rs, 0, rd, 0, 0x09) &&
           emit_word(buffer, word);
}
