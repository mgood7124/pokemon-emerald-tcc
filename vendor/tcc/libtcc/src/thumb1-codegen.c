#include "thumb1-codegen.h"
#include "arm-emit.h"
#include "thumb1-encode.h"
#include <limits.h>
#include <string.h>

int thumb1_codegen_callee_saved_mask(uint16_t allocated_regs,
                                     uint16_t *saved_regs)
{
    if (!saved_regs || (allocated_regs & ~THUMB1_REG_ALLOCATABLE_MASK))
        return 0;
    *saved_regs = allocated_regs & THUMB1_REG_CALLEE_SAVED_MASK;
    return 1;
}

static void thumb1_write16(uint8_t *out, uint16_t instruction)
{
    ArmEmitStream stream;
    /* Callers validate the complete output capacity before writing. */
    if (arm_emit_stream_init(&stream, out, 2, 0, ARM_EMIT_MODE_THUMB1))
        (void)arm_emit_stream_u16(&stream, instruction);
}

/* Patch only a complete, already-emitted Thumb halfword. The stream's
   current offset is the code end, so stale/out-of-range fixups are rejected. */
static int thumb1_patch16(uint8_t *code, size_t code_size, size_t offset,
                          uint16_t instruction)
{
    ArmEmitStream stream;
    return arm_emit_stream_init(&stream, code, code_size, code_size,
                                ARM_EMIT_MODE_THUMB1) &&
           arm_emit_stream_patch16(&stream, offset, instruction);
}

size_t thumb1_codegen_return_imm8(uint8_t *out, size_t capacity, unsigned imm8)
{
    uint16_t mov, bx;
    if (!out || capacity < 4 || !thumb1_mov_imm(&mov, 0, imm8) ||
        !thumb1_bx(&bx, 14))
        return 0;
    thumb1_write16(out, mov);
    thumb1_write16(out + 2, bx);
    return 4;
}

/*
 * Return an arbitrary 32-bit constant. Values encodable by MOVS use the
 * two-instruction leaf path; other values use an aligned PC-relative
 * literal word immediately after BX LR.
 */
size_t thumb1_codegen_return_imm32(uint8_t *out, size_t capacity,
                                   uint32_t value)
{
    uint16_t instruction, bx;
    if (!out || !thumb1_bx(&bx, 14))
        return 0;
    if (value <= 255u) {
        if (capacity < 4 || !thumb1_mov_imm(&instruction, 0, value))
            return 0;
        thumb1_write16(out, instruction);
        thumb1_write16(out + 2, bx);
        return 4;
    }
    if (capacity < 8 || !thumb1_ldr_literal(&instruction, 0, 0))
        return 0;
    thumb1_write16(out, instruction);
    thumb1_write16(out + 2, bx);
    /* At offset zero, Align(PC, 4) is four: the literal follows BX LR. */
    out[4] = (uint8_t)value;
    out[5] = (uint8_t)(value >> 8);
    out[6] = (uint8_t)(value >> 16);
    out[7] = (uint8_t)(value >> 24);
    return 8;
}

size_t thumb1_codegen_return_reg(uint8_t *out, size_t capacity, unsigned reg)
{
    uint16_t mov, bx;
    size_t length = reg == 0 ? 2 : 4;
    if (!out || capacity < length || reg > 7 || !thumb1_bx(&bx, 14))
        return 0;
    if (reg != 0) {
        if (!thumb1_hi_reg(&mov, 2, 0, reg))
            return 0;
        thumb1_write16(out, mov);
        thumb1_write16(out + 2, bx);
    } else {
        thumb1_write16(out, bx);
    }
    return length;
}

size_t thumb1_codegen_return_sum_imm8(uint8_t *out, size_t capacity,
                                      unsigned lhs, unsigned rhs)
{
    uint16_t mov, add, bx;
    if (!out || capacity < 6 ||
        !thumb1_mov_imm(&mov, 0, lhs) ||
        !thumb1_add_imm(&add, 0, rhs) ||
        !thumb1_bx(&bx, 14))
        return 0;
    thumb1_write16(out, mov);
    thumb1_write16(out + 2, add);
    thumb1_write16(out + 4, bx);
    return 6;
}

/* Emit the AAPCS two-register integer addition leaf: r0 = r0 + r1. */
size_t thumb1_codegen_return_sum_args(uint8_t *out, size_t capacity)
{
    uint16_t add, bx;
    if (!out || capacity < 4 ||
        !thumb1_add_sub_reg(&add, 0, 0, 1, 0, 0) ||
        !thumb1_bx(&bx, 14))
        return 0;
    thumb1_write16(out, add);
    thumb1_write16(out + 2, bx);
    return 4;
}

/*
 * The push/pop pair contains popcount(saved_regs)+1 words (LR/PC). Add
 * enough local padding that the total frame size is a multiple of 8.
 */
static int thumb1_frame_size(uint16_t saved_regs, unsigned local_bytes,
                             unsigned *frame_bytes)
{
    unsigned count = 1, padding, i;
    if (!frame_bytes || (saved_regs & 0xff00u) ||
        (local_bytes & 3u) != 0) return 0;
    for (i = 0; i < 8; ++i)
        if (saved_regs & (1u << i)) ++count;
    padding = (8u - ((count * 4u + local_bytes) & 7u)) & 7u;
    if (local_bytes > UINT_MAX - padding) return 0;
    *frame_bytes = local_bytes + padding;
    return 1;
}

/* Thumb-1 SP adjustments encode at most 508 bytes per instruction. */
static size_t thumb1_sp_adjust_count(unsigned frame_bytes)
{
    return frame_bytes / 508u + (frame_bytes % 508u != 0);
}

static void thumb1_emit_sp_adjustments(uint8_t *out, unsigned frame_bytes,
                                       int subtract)
{
    while (frame_bytes) {
        uint16_t instruction;
        unsigned chunk = frame_bytes > 508u ? 508u : frame_bytes;
        /* frame sizes are word aligned; so is the 508-byte chunk. */
        (void)thumb1_adjust_sp(&instruction, chunk, subtract);
        thumb1_write16(out, instruction);
        out += 2;
        frame_bytes -= chunk;
    }
}

size_t thumb1_codegen_prologue(uint8_t *out, size_t capacity,
                               uint16_t saved_regs, unsigned local_bytes)
{
    uint16_t push;
    unsigned frame;
    size_t adjustments, length;
    if (!out || !thumb1_frame_size(saved_regs, local_bytes, &frame) ||
        !thumb1_push(&push, saved_regs, 1))
        return 0;
    adjustments = thumb1_sp_adjust_count(frame);
    if (adjustments > (SIZE_MAX - 2u) / 2u) return 0;
    length = 2u + adjustments * 2u;
    if (capacity < length) return 0;
    thumb1_write16(out, push);
    if (frame) thumb1_emit_sp_adjustments(out + 2, frame, 1);
    return length;
}

size_t thumb1_codegen_epilogue(uint8_t *out, size_t capacity,
                               uint16_t saved_regs, unsigned local_bytes)
{
    uint16_t pop;
    unsigned frame;
    size_t adjustments, length;
    if (!out || !thumb1_frame_size(saved_regs, local_bytes, &frame) ||
        !thumb1_pop(&pop, saved_regs, 1))
        return 0;
    adjustments = thumb1_sp_adjust_count(frame);
    if (adjustments > (SIZE_MAX - 2u) / 2u) return 0;
    length = 2u + adjustments * 2u;
    if (capacity < length) return 0;
    if (frame) thumb1_emit_sp_adjustments(out, frame, 0);
    thumb1_write16(out + adjustments * 2u, pop);
    return length;
}

/* Derive callee-saved registers from the allocator's complete usage mask. */
size_t thumb1_codegen_prologue_for_allocated(uint8_t *out, size_t capacity,
                                             uint16_t allocated_regs,
                                             unsigned local_bytes)
{
    uint16_t saved_regs;
    if (!thumb1_codegen_callee_saved_mask(allocated_regs, &saved_regs))
        return 0;
    return thumb1_codegen_prologue(out, capacity, saved_regs, local_bytes);
}

size_t thumb1_codegen_epilogue_for_allocated(uint8_t *out, size_t capacity,
                                             uint16_t allocated_regs,
                                             unsigned local_bytes)
{
    uint16_t saved_regs;
    if (!thumb1_codegen_callee_saved_mask(allocated_regs, &saved_regs))
        return 0;
    return thumb1_codegen_epilogue(out, capacity, saved_regs, local_bytes);
}

/*
 * Patch pre-reserved function-frame slots after register allocation. The
 * compiler can reserve these slots before the body, then supply the final
 * r4-r7 usage mask and local-frame size at function end. Unused halfwords
 * are filled with Thumb NOPs. Slot ranges must not overlap.
 *
 * Both slots are validated before either is modified, making failure atomic.
 */
int thumb1_codegen_patch_allocated_frame(uint8_t *prologue, size_t prologue_capacity,
                                         uint8_t *epilogue, size_t epilogue_capacity,
                                         uint16_t allocated_regs,
                                         unsigned local_bytes)
{
    uint16_t saved_regs, instruction;
    unsigned frame;
    size_t length, i;
    uintptr_t prologue_start, epilogue_start;

    if (!prologue || !epilogue ||
        (prologue_capacity & 1u) || (epilogue_capacity & 1u))
        return 0;
    prologue_start = (uintptr_t)prologue;
    epilogue_start = (uintptr_t)epilogue;
    if (prologue_capacity > UINTPTR_MAX - prologue_start ||
        epilogue_capacity > UINTPTR_MAX - epilogue_start ||
        (prologue_start < epilogue_start + epilogue_capacity &&
         epilogue_start < prologue_start + prologue_capacity) ||
        !thumb1_codegen_callee_saved_mask(allocated_regs, &saved_regs) ||
        !thumb1_frame_size(saved_regs, local_bytes, &frame) ||
        !thumb1_push(&instruction, saved_regs, 1) ||
        !thumb1_pop(&instruction, saved_regs, 1) ||
        !thumb1_nop(&instruction))
        return 0;

    length = 2u + thumb1_sp_adjust_count(frame) * 2u;
    if (length > prologue_capacity || length > epilogue_capacity)
        return 0;

    if (thumb1_codegen_prologue_for_allocated(prologue, prologue_capacity,
                                               allocated_regs, local_bytes) != length ||
        thumb1_codegen_epilogue_for_allocated(epilogue, epilogue_capacity,
                                               allocated_regs, local_bytes) != length)
        return 0;

    for (i = length; i < prologue_capacity; i += 2)
        thumb1_write16(prologue + i, instruction);
    for (i = length; i < epilogue_capacity; i += 2)
        thumb1_write16(epilogue + i, instruction);
    return 1;
}

/* Emit a variable Thumb-1 shift. The destination is also the value
   input; source supplies the register shift count. */
int thumb1_codegen_shift_reg(uint16_t *instruction, unsigned operation,
                             unsigned destination, unsigned source)
{
    static const unsigned opcodes[] = { 2, 3, 4 };
    if (!instruction || operation >= sizeof(opcodes) / sizeof(opcodes[0]) ||
        destination > 7 || source > 7)
        return 0;
    return thumb1_alu_reg(instruction, opcodes[operation], destination, source);
}

int thumb1_codegen_alu_reg(uint16_t *instruction, unsigned operation,
                           unsigned destination, unsigned source)
{
    if (!instruction || destination > 7 || source > 7)
        return 0;
    switch (operation) {
    case 0:
        return thumb1_add_sub_reg(instruction, destination, destination,
                                  source, 0, 0);
    case 1:
        return thumb1_add_sub_reg(instruction, destination, destination,
                                  source, 1, 0);
    case 2: return thumb1_alu_reg(instruction, 0, destination, source);
    case 3: return thumb1_alu_reg(instruction, 1, destination, source);
    case 4: return thumb1_alu_reg(instruction, 12, destination, source);
    case 5: return thumb1_alu_reg(instruction, 13, destination, source);
    case 6: return thumb1_alu_reg(instruction, 14, destination, source);
    default: return 0;
    }
}

/* operation: 0 ADD, 1 SUB, 2 AND, 3 EOR, 4 ORR, 5 MUL, 6 BIC. */
size_t thumb1_codegen_return_binary_args(uint8_t *out, size_t capacity,
                                         unsigned operation)
{
    uint16_t op, bx;
    int valid;
    if (!out || capacity < 4) return 0;
    switch (operation) {
    case 0: valid = thumb1_add_sub_reg(&op, 0, 0, 1, 0, 0); break;
    case 1: valid = thumb1_add_sub_reg(&op, 0, 0, 1, 1, 0); break;
    case 2: valid = thumb1_alu_reg(&op, 0, 0, 1); break;
    case 3: valid = thumb1_alu_reg(&op, 1, 0, 1); break;
    case 4: valid = thumb1_alu_reg(&op, 12, 0, 1); break;
    case 5: valid = thumb1_alu_reg(&op, 13, 0, 1); break;
    case 6: valid = thumb1_alu_reg(&op, 14, 0, 1); break;
    default: return 0;
    }
    if (!valid || !thumb1_bx(&bx, 14)) return 0;
    thumb1_write16(out, op);
    thumb1_write16(out + 2, bx);
    return 4;
}

/*
 * AAPCS indexed load: base r0, byte offset r1, result r0.
 */
size_t thumb1_codegen_return_load_indexed_args(uint8_t *out, size_t capacity,
                                                unsigned width, int sign_extend)
{
    uint16_t load, bx;
    if (!out || capacity < 4 ||
        !thumb1_ldr_str_reg(&load, 1, 0, 0, 1, width, sign_extend) ||
        !thumb1_bx(&bx, 14))
        return 0;
    thumb1_write16(out, load);
    thumb1_write16(out + 2, bx);
    return 4;
}

/* Store r2 at [r0, r1], then return the stored value in r0. */
size_t thumb1_codegen_return_store_indexed_args(uint8_t *out, size_t capacity,
                                                 unsigned width)
{
    uint16_t store, move, bx;
    if (!out || capacity < 6 ||
        !thumb1_ldr_str_reg(&store, 0, 2, 0, 1, width, 0) ||
        !thumb1_hi_reg(&move, 2, 0, 2) ||
        !thumb1_bx(&bx, 14))
        return 0;
    thumb1_write16(out, store);
    thumb1_write16(out + 2, move);
    thumb1_write16(out + 4, bx);
    return 6;
}

/* Variable shifts: r0 is the value and r1 is the shift count. */
size_t thumb1_codegen_return_shift_args(uint8_t *out, size_t capacity,
                                        unsigned operation)
{
    uint16_t shift, bx;
    unsigned opcode;
    switch (operation) {
    case 0: opcode = 2; break; /* LSL */
    case 1: opcode = 3; break; /* LSR */
    case 2: opcode = 4; break; /* ASR */
    case 3: opcode = 7; break; /* ROR */
    default: return 0;
    }
    if (!out || capacity < 4 ||
        !thumb1_alu_reg(&shift, opcode, 0, 1) ||
        !thumb1_bx(&bx, 14))
        return 0;
    thumb1_write16(out, shift);
    thumb1_write16(out + 2, bx);
    return 4;
}

/* Unary Thumb ALU operations: NEG r0,r0 or MVN r0,r0. */
size_t thumb1_codegen_return_unary(uint8_t *out, size_t capacity,
                                   unsigned operation)
{
    uint16_t unary, bx;
    unsigned opcode;
    if (operation > 1) return 0;
    opcode = operation == 0 ? 9u : 15u;
    if (!out || capacity < 4 ||
        !thumb1_alu_reg(&unary, opcode, 0, 0) ||
        !thumb1_bx(&bx, 14))
        return 0;
    thumb1_write16(out, unary);
    thumb1_write16(out + 2, bx);
    return 4;
}

/*
 * Emit an AAPCS comparison predicate: return the selected condition on
 * (r0 - r1) as 1 or 0. condition uses the Thumb-1 condition-code encoding
 * (EQ=0 through LE=13); AL and NV are intentionally rejected.
 */
size_t thumb1_codegen_return_compare_args(uint8_t *out, size_t capacity,
                                          unsigned condition)
{
    uint16_t cmp, branch, zero, one, bx;
    if (!out || capacity < 12 || condition > 13 ||
        !thumb1_alu_reg(&cmp, 10, 0, 1) ||
        !thumb1_cond_branch(&branch, condition, 2) ||
        !thumb1_mov_imm(&zero, 0, 0) ||
        !thumb1_mov_imm(&one, 0, 1) ||
        !thumb1_bx(&bx, 14))
        return 0;
    thumb1_write16(out, cmp);
    thumb1_write16(out + 2, branch);
    thumb1_write16(out + 4, zero);
    thumb1_write16(out + 6, bx);
    thumb1_write16(out + 8, one);
    thumb1_write16(out + 10, bx);
    return 12;
}

/*
 * Compare r0 with an immediate constant. Thumb-1 has a dedicated CMP
 * immediate encoding, which is important for the constant-heavy control
 * flow in embedded C. Return the selected condition as an int in r0.
 */
size_t thumb1_codegen_return_compare_imm8(uint8_t *out, size_t capacity,
                                          unsigned immediate,
                                          unsigned condition)
{
    uint16_t cmp, branch, zero, one, bx;
    if (!out || capacity < 12 || immediate > 255u || condition > 13u ||
        !thumb1_cmp_imm(&cmp, 0, immediate) ||
        !thumb1_cond_branch(&branch, condition, 2) ||
        !thumb1_mov_imm(&zero, 0, 0) ||
        !thumb1_mov_imm(&one, 0, 1) ||
        !thumb1_bx(&bx, 14))
        return 0;
    thumb1_write16(out, cmp);
    thumb1_write16(out + 2, branch);
    thumb1_write16(out + 4, zero);
    thumb1_write16(out + 6, bx);
    thumb1_write16(out + 8, one);
    thumb1_write16(out + 10, bx);
    return 12;
}

/*
 * Patch a forward or backward branch after labels have been laid out.
 * Validate the complete request before touching the instruction bytes.
 */
int thumb1_codegen_patch_branch(uint8_t *code, size_t code_size,
                                size_t instruction_offset,
                                size_t target_offset, int condition)
{
    uint16_t instruction;
    int displacement;
    if (!code || (instruction_offset & 1u) || (target_offset & 1u) ||
        instruction_offset > code_size || code_size - instruction_offset < 2 ||
        target_offset > code_size || condition < -1 || condition > 13 ||
        instruction_offset > (size_t)(INT_MAX - 4) || target_offset > (size_t)INT_MAX)
        return 0;
    /* Reject stale fixups instead of rewriting an unrelated Thumb opcode. */
    {
        uint16_t existing = (uint16_t)(code[instruction_offset] |
                              ((uint16_t)code[instruction_offset + 1] << 8));
        if (condition == -1) {
            if ((existing & 0xf800u) != 0xe000u)
                return 0;
        } else if ((existing & 0xff00u) !=
                   (uint16_t)(0xd000u | ((unsigned)condition << 8))) {
            return 0;
        }
    }
    displacement = (int)target_offset - ((int)instruction_offset + 4);
    if (condition == -1) {
        if (!thumb1_branch(&instruction, displacement))
            return 0;
    } else if (!thumb1_cond_branch(&instruction, (unsigned)condition,
                                   displacement)) {
        return 0;
    }
    return thumb1_patch16(code, code_size, instruction_offset,
                           instruction);
}

/*
 * Reserve a PC-relative LDR literal at the current end of the stream.
 * The literal itself is appended only after the caller has completed code
 * layout, allowing ordinary instructions/branches to be emitted meanwhile.
 */
int thumb1_codegen_emit_literal_load(uint8_t *code, size_t capacity,
                                     size_t *code_size, unsigned rd,
                                     uint32_t value,
                                     Thumb1LiteralFixup *fixup)
{
    uint16_t instruction;
    size_t site;
    if (!code || !code_size || !fixup || (*code_size & 1u) ||
        *code_size > capacity || capacity - *code_size < 2 ||
        !thumb1_ldr_literal(&instruction, rd, 0))
        return 0;
    site = *code_size;
    thumb1_write16(code + site, instruction);
    *code_size = site + 2;
    fixup->instruction_offset = site;
    fixup->value = value;
    return 1;
}

/*
 * Append one aligned word and patch its LDR. A failed request leaves both
 * the stream length and all bytes unchanged.
 */
/*
 * Resolve a group of pending literal loads into one branch-protected pool.
 * Equal constants share one word. Pool entries retain first-use order; if
 * any load cannot reach its entry, the operation fails without changing
 * the emitted stream. Callers can then flush a smaller pool earlier.
 */
int thumb1_codegen_resolve_literal_pool(uint8_t *code, size_t capacity,
                                        size_t *code_size,
                                        const Thumb1LiteralFixup *fixups,
                                        size_t fixup_count)
{
    size_t old_size, padding, pool_offset, unique_count = 0;
    size_t i, j, ordinal, literal_offset, pc, pool_end;
    uint16_t nop, branch, instruction;
    if (!code || !code_size || !fixups || fixup_count == 0 ||
        (*code_size & 1u) || *code_size > capacity ||
        *code_size > SIZE_MAX - 6u)
        return 0;
    old_size = *code_size;
    padding = (4u - ((old_size + 2u) & 3u)) & 3u;
    if (padding > 2u || old_size > SIZE_MAX - 2u - padding)
        return 0;
    pool_offset = old_size + 2u + padding;

    /* Count distinct values without allocating or modifying caller memory. */
    for (i = 0; i < fixup_count; ++i) {
        int seen = 0;
        if ((fixups[i].instruction_offset & 1u) ||
            fixups[i].instruction_offset > old_size ||
            old_size - fixups[i].instruction_offset < 2 ||
            fixups[i].instruction_offset > SIZE_MAX - 4)
            return 0;
        instruction = (uint16_t)(code[fixups[i].instruction_offset] |
                      ((uint16_t)code[fixups[i].instruction_offset + 1] << 8));
        if ((instruction & 0xf800u) != 0x4800u)
            return 0;
        /*
         * A site may occur only once in a fixup set. Repeating the same
         * value would silently patch it twice; repeating a different value
         * makes the final pool reference depend on iteration order.
         */
        for (j = 0; j < i; ++j) {
            if (fixups[j].instruction_offset == fixups[i].instruction_offset)
                return 0;
            if (fixups[j].value == fixups[i].value)
                seen = 1;
        }
        if (!seen) {
            if (unique_count == SIZE_MAX / 4u)
                return 0;
            ++unique_count;
        }
    }
    if (unique_count > (SIZE_MAX - pool_offset) / 4u)
        return 0;
    pool_end = pool_offset + unique_count * 4u;
    if (pool_end > capacity || pool_end > (size_t)INT_MAX)
        return 0;
    if (!thumb1_branch(&branch, (int)(pool_end - (old_size + 4u))) ||
        (padding && !thumb1_nop(&nop)))
        return 0;

    /*
     * Visit each unique value in first-use order and validate every load
     * that references it. This avoids recomputing a pool ordinal separately
     * for every fixup (cubic worst-case work) while requiring no allocation.
     */
    ordinal = 0;
    for (i = 0; i < fixup_count; ++i) {
        int seen = 0;
        for (j = 0; j < i; ++j) {
            if (fixups[j].value == fixups[i].value) {
                seen = 1;
                break;
            }
        }
        if (seen)
            continue;
        literal_offset = pool_offset + ordinal * 4u;
        for (j = i; j < fixup_count; ++j) {
            if (fixups[j].value == fixups[i].value) {
                pc = (fixups[j].instruction_offset + 4u) & ~(size_t)3u;
                if (literal_offset < pc || literal_offset - pc > 1020u)
                    return 0;
            }
        }
        ++ordinal;
    }

    /* All checks have passed: append branch, alignment, and unique words. */
    thumb1_write16(code + old_size, branch);
    if (padding)
        thumb1_write16(code + old_size + 2u, nop);
    ordinal = 0;
    for (i = 0; i < fixup_count; ++i) {
        int seen = 0;
        for (j = 0; j < i; ++j) {
            if (fixups[j].value == fixups[i].value) {
                seen = 1;
                break;
            }
        }
        if (seen)
            continue;
        literal_offset = pool_offset + ordinal * 4u;
        code[literal_offset] = (uint8_t)fixups[i].value;
        code[literal_offset + 1] = (uint8_t)(fixups[i].value >> 8);
        code[literal_offset + 2] = (uint8_t)(fixups[i].value >> 16);
        code[literal_offset + 3] = (uint8_t)(fixups[i].value >> 24);
        for (j = i; j < fixup_count; ++j) {
            if (fixups[j].value == fixups[i].value)
                (void)thumb1_codegen_patch_ldr_literal(
                    code, pool_end, fixups[j].instruction_offset,
                    literal_offset);
        }
        ++ordinal;
    }
    *code_size = pool_end;
    return 1;
}

int thumb1_codegen_resolve_literal_load(uint8_t *code, size_t capacity,
                                        size_t *code_size,
                                        const Thumb1LiteralFixup *fixup)
{
    return thumb1_codegen_resolve_literal_pool(code, capacity, code_size,
                                                fixup, 1);
}

/*
 * Resolve a PC-relative literal load. Thumb aligns (instruction + 4) down
 * to a word boundary; the literal must be a forward, word-aligned word
 * within the 1020-byte LDR literal reach.
 */
int thumb1_codegen_patch_ldr_literal(uint8_t *code, size_t code_size,
                                     size_t instruction_offset,
                                     size_t literal_offset)
{
    uint16_t instruction;
    size_t pc;
    unsigned displacement;
    if (!code || (instruction_offset & 1u) ||
        instruction_offset > code_size || code_size - instruction_offset < 2 ||
        instruction_offset > SIZE_MAX - 4 ||
        literal_offset > code_size || code_size - literal_offset < 4)
        return 0;
    instruction = (uint16_t)(code[instruction_offset] |
                            ((uint16_t)code[instruction_offset + 1] << 8));
    if ((instruction & 0xf800u) != 0x4800u)
        return 0;
    pc = (instruction_offset + 4u) & ~(size_t)3u;
    if (literal_offset < pc || ((literal_offset - pc) & 3u))
        return 0;
    displacement = (unsigned)(literal_offset - pc);
    if (displacement > 1020u)
        return 0;
    instruction = (uint16_t)((instruction & 0xff00u) |
                             (displacement >> 2));
    return thumb1_patch16(code, code_size, instruction_offset,
                           instruction);
}

/*
 * Resolve ADR Rd,label. Its PC base is the same aligned PC as LDR literal,
 * but unlike LDR the target is an address and need not contain four bytes.
 */
int thumb1_codegen_patch_adr(uint8_t *code, size_t code_size,
                             size_t instruction_offset, size_t target_offset)
{
    uint16_t instruction;
    size_t pc;
    unsigned displacement;
    if (!code || (instruction_offset & 1u) ||
        instruction_offset > code_size || code_size - instruction_offset < 2 ||
        instruction_offset > SIZE_MAX - 4 || target_offset > code_size)
        return 0;
    instruction = (uint16_t)(code[instruction_offset] |
                            ((uint16_t)code[instruction_offset + 1] << 8));
    if ((instruction & 0xf800u) != 0xa000u)
        return 0;
    pc = (instruction_offset + 4u) & ~(size_t)3u;
    if (target_offset < pc || ((target_offset - pc) & 3u))
        return 0;
    displacement = (unsigned)(target_offset - pc);
    if (displacement > 1020u)
        return 0;
    instruction = (uint16_t)((instruction & 0xff00u) |
                             (displacement >> 2));
    return thumb1_patch16(code, code_size, instruction_offset,
                           instruction);
}


/*
 * Append one SP-relative word access for compiler-generated local variables.
 * Validate the complete request before touching either code or code_size.
 */
int thumb1_codegen_emit_sp_word_access(uint8_t *code, size_t capacity,
                                       size_t *code_size, int load,
                                       unsigned rd, unsigned byte_offset)
{
    uint16_t instruction;
    if (!code || !code_size || (load != 0 && load != 1) ||
        (*code_size & 1u) || *code_size > capacity ||
        capacity - *code_size < 2 ||
        !thumb1_ldr_str_sp(&instruction, load, rd, byte_offset))
        return 0;
    thumb1_write16(code + *code_size, instruction);
    *code_size += 2;
    return 1;
}

void thumb1_codegen_label_init(Thumb1Label *label)
{
    if (!label) return;
    label->code_offset = 0;
    label->bound = 0;
}

int thumb1_codegen_bind_label(Thumb1Label *label, size_t code_offset, size_t code_size)
{
    if (!label || (code_offset & 1u) || code_offset > code_size ||
        code_offset > (size_t)INT_MAX || label->bound) return 0;
    label->code_offset = code_offset;
    label->bound = 1;
    return 1;
}

int thumb1_codegen_emit_branch(uint8_t *code, size_t capacity, size_t *code_size,
                               int condition, Thumb1BranchFixup *fixup)
{
    uint16_t instruction;
    size_t offset;
    if (!code || !code_size || !fixup || condition < -1 || condition > 13 ||
        (*code_size & 1u) || *code_size > capacity || capacity - *code_size < 2 ||
        *code_size > (size_t)(INT_MAX - 4)) return 0;
    if (condition == -1) {
        if (!thumb1_branch(&instruction, 0)) return 0;
    } else if (!thumb1_cond_branch(&instruction, (unsigned)condition, 0)) return 0;
    offset = *code_size;
    thumb1_write16(code + offset, instruction);
    *code_size = offset + 2;
    fixup->instruction_offset = offset;
    fixup->condition = condition;
    return 1;
}

int thumb1_codegen_resolve_branch(uint8_t *code, size_t code_size,
                                  const Thumb1BranchFixup *fixup,
                                  const Thumb1Label *label)
{
    if (!fixup || !label || !label->bound || fixup->condition < -1 || fixup->condition > 13)
        return 0;
    return thumb1_codegen_patch_branch(code, code_size, fixup->instruction_offset,
                                       label->code_offset, fixup->condition);
}

/* Emit a placeholder BL pair; both halfwords are patched atomically later. */
int thumb1_codegen_emit_call(uint8_t *code, size_t capacity, size_t *code_size,
                             Thumb1CallFixup *fixup)
{
    uint16_t first, second;
    size_t offset;
    if (!code || !code_size || !fixup || (*code_size & 1u) ||
        *code_size > capacity || capacity - *code_size < 4 ||
        *code_size > (size_t)(INT_MAX - 4) || !thumb1_bl(&first, &second, 0))
        return 0;
    offset = *code_size;
    thumb1_write16(code + offset, first);
    thumb1_write16(code + offset + 2, second);
    *code_size = offset + 4;
    fixup->instruction_offset = offset;
    return 1;
}

/*
 * Emit a small non-leaf AAPCS wrapper. Saving r4 together with LR keeps
 * SP 8-byte aligned at the call site; r4 is restored and r0 (the callee's
 * return value) is left untouched.
 */
int thumb1_codegen_emit_call_wrapper(uint8_t *code, size_t capacity,
                                     size_t *code_size,
                                     Thumb1CallFixup *fixup)
{
    uint16_t push, pop;
    size_t start;
    if (!code || !code_size || !fixup || (*code_size & 1u) ||
        *code_size > capacity || capacity - *code_size < 8 ||
        !thumb1_push(&push, 1u << 4, 1) ||
        !thumb1_pop(&pop, 1u << 4, 1))
        return 0;
    start = *code_size;
    thumb1_write16(code + start, push);
    *code_size = start + 2;
    if (!thumb1_codegen_emit_call(code, capacity, code_size, fixup)) {
        *code_size = start;
        return 0;
    }
    thumb1_write16(code + *code_size, pop);
    *code_size += 2;
    return 1;
}

/*
 * Compose the tested frame primitives around a deferred BL. The frame
 * helper includes LR in the saved set, pads to AAPCS 8-byte alignment,
 * and restores through PC without disturbing the callee's r0 result.
 */
int thumb1_codegen_emit_framed_call(uint8_t *code, size_t capacity,
                                    size_t *code_size, uint16_t saved_regs,
                                    unsigned local_bytes,
                                    Thumb1CallFixup *fixup)
{
    uint16_t push, pop;
    unsigned frame;
    size_t start, adjustments, prologue, epilogue, call_size;
    if (!code || !code_size || !fixup || (*code_size & 1u) ||
        *code_size > capacity ||
        !thumb1_frame_size(saved_regs, local_bytes, &frame) ||
        !thumb1_push(&push, saved_regs, 1) ||
        !thumb1_pop(&pop, saved_regs, 1))
        return 0;
    start = *code_size;
    adjustments = thumb1_sp_adjust_count(frame);
    if (adjustments > (SIZE_MAX - 2u) / 2u) return 0;
    prologue = 2u + adjustments * 2u;
    epilogue = prologue;
    if (prologue > SIZE_MAX - 4u - epilogue ||
        capacity - start < prologue + 4u + epilogue)
        return 0;

    /*
     * All validation and capacity checks are complete. Emit the frame
     * directly into the destination so large frames need no fixed scratch
     * arrays and a short buffer remains an atomic failure.
     */
    (void)thumb1_codegen_prologue(code + start, capacity - start,
                                  saved_regs, local_bytes);
    *code_size = start + prologue;
    if (!thumb1_codegen_emit_call(code, capacity, code_size, fixup)) {
        *code_size = start;
        return 0;
    }
    call_size = *code_size;
    (void)thumb1_codegen_epilogue(code + call_size, capacity - call_size,
                                  saved_regs, local_bytes);
    *code_size = call_size + epilogue;
    return 1;
}

/* Resolve a BL using target - (instruction address + 4), as ARMv4T requires. */
int thumb1_codegen_resolve_call(uint8_t *code, size_t code_size,
                                const Thumb1CallFixup *fixup,
                                const Thumb1Label *label)
{
    uint16_t first, second;
    int displacement;
    size_t site;
    if (!code || !fixup || !label || !label->bound ||
        (fixup->instruction_offset & 1u) || (label->code_offset & 1u))
        return 0;
    site = fixup->instruction_offset;
    if (site > code_size || code_size - site < 4 ||
        site > (size_t)(INT_MAX - 4) || label->code_offset > (size_t)INT_MAX)
        return 0;
    /* A stale or corrupted fixup must never rewrite arbitrary instructions. */
    first = (uint16_t)(code[site] | ((uint16_t)code[site + 1] << 8));
    second = (uint16_t)(code[site + 2] | ((uint16_t)code[site + 3] << 8));
    if ((first & 0xf800u) != 0xf000u ||
        (second & 0xf800u) != 0xf800u)
        return 0;
    displacement = (int)label->code_offset - ((int)site + 4);
    if (!thumb1_bl(&first, &second, displacement))
        return 0;
    if (!thumb1_patch16(code, code_size, site, first) ||
        !thumb1_patch16(code, code_size, site + 2, second))
        return 0;
    return 1;
}

/*
 * Exercise the compiler-facing local-variable pieces together. The single
 * word slot is kept 8-byte aligned at function entry/call boundaries by the
 * standard frame helpers; r0 is stored and reloaded before returning.
 */
/*
 * Spill one argument to a local, reload it, apply NEG or MVN, and return.
 * The frame remains 8-byte aligned and uses the common SP-relative accessors.
 */
size_t thumb1_codegen_return_local_unary_arg(uint8_t *out, size_t capacity,
                                              unsigned operation)
{
    size_t used, prologue, epilogue;
    uint8_t unary[4];
    if (!out || capacity < 14 ||
        thumb1_codegen_return_unary(unary, sizeof(unary), operation) != 4)
        return 0;
    prologue = thumb1_codegen_prologue(out, capacity, 0, 4);
    if (prologue != 4)
        return 0;
    used = prologue;
    if (!thumb1_codegen_emit_sp_word_access(out, capacity, &used, 0, 0, 0) ||
        !thumb1_codegen_emit_sp_word_access(out, capacity, &used, 1, 0, 0))
        return 0;
    memcpy(out + used, unary, 2);
    used += 2;
    epilogue = thumb1_codegen_epilogue(out + used, capacity - used, 0, 4);
    if (epilogue != 4)
        return 0;
    return used + epilogue;
}

size_t thumb1_codegen_return_local_word_arg(uint8_t *out, size_t capacity)
{
    size_t prologue, epilogue, used;
    if (!out || capacity < 12)
        return 0;
    prologue = thumb1_codegen_prologue(out, capacity, 0, 4);
    if (prologue != 4)
        return 0;
    used = prologue;
    if (!thumb1_codegen_emit_sp_word_access(out, capacity, &used, 0, 0, 0) ||
        !thumb1_codegen_emit_sp_word_access(out, capacity, &used, 1, 0, 0))
        return 0;
    epilogue = thumb1_codegen_epilogue(out + used, capacity - used, 0, 4);
    if (epilogue != 4)
        return 0;
    return used + epilogue;
}

/*
 * A slightly richer local-variable lowering example: two incoming AAPCS
 * arguments are spilled to distinct stack slots, reloaded, and added.
 */
/*
 * Lower a two-argument operation through two stack locals. This exercises
 * the same spill/reload path used when register pressure forces values into
 * the frame, while keeping the operation selection explicit and validated.
 */
size_t thumb1_codegen_return_local_binary_args(uint8_t *out, size_t capacity,
                                                unsigned operation)
{
    size_t used, prologue, epilogue;
    uint8_t binary[4];
    size_t operation_length;
    if (!out || capacity < 18)
        return 0;
    /* 0..6 are integer ALU operations; 7..10 are variable shifts. */
    operation_length = operation <= 6
        ? thumb1_codegen_return_binary_args(binary, sizeof(binary), operation)
        : operation <= 10
            ? thumb1_codegen_return_shift_args(binary, sizeof(binary), operation - 7)
            : 0;
    if (operation_length != 4)
        return 0;
    prologue = thumb1_codegen_prologue(out, capacity, 0, 8);
    if (prologue != 4)
        return 0;
    used = prologue;
    if (!thumb1_codegen_emit_sp_word_access(out, capacity, &used, 0, 0, 0) ||
        !thumb1_codegen_emit_sp_word_access(out, capacity, &used, 0, 1, 4) ||
        !thumb1_codegen_emit_sp_word_access(out, capacity, &used, 1, 0, 0) ||
        !thumb1_codegen_emit_sp_word_access(out, capacity, &used, 1, 1, 4))
        return 0;
    memcpy(out + used, binary, 2);
    used += 2;
    epilogue = thumb1_codegen_epilogue(out + used, capacity - used, 0, 8);
    if (epilogue != 4)
        return 0;
    return used + epilogue;
}

size_t thumb1_codegen_return_local_sum_args(uint8_t *out, size_t capacity)
{
    return thumb1_codegen_return_local_binary_args(out, capacity, 0);
}

/* Emit (r0 == r1) ? 1 : 0. */
size_t thumb1_codegen_return_equal_args(uint8_t *out, size_t capacity)
{
    return thumb1_codegen_return_compare_args(out, capacity, 0);
}
