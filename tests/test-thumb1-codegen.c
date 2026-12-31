#include <assert.h>
#include <stdint.h>
#include <limits.h>
#include <string.h>
#include "../vendor/tcc/libtcc/src/thumb1-codegen.h"

int main(void)
{
    uint8_t code[16];
    const uint8_t return_42[] = { 0x2a, 0x20, 0x70, 0x47 };
    const uint8_t return_r3[] = { 0x18, 0x00, 0x70, 0x47 };
    const uint8_t return_r0[] = { 0x70, 0x47 };
    const uint8_t return_sum_args[] = { 0x08, 0x18, 0x70, 0x47 };
    const uint8_t return_equal_args[] = {
        0x88, 0x42, /* cmp r0, r1 */
        0x01, 0xd0, /* beq +2 (to true case) */
        0x00, 0x20, /* mov r0, #0 */
        0x70, 0x47, /* bx lr */
        0x01, 0x20, /* mov r0, #1 */
        0x70, 0x47  /* bx lr */
    };
    const uint8_t return_sub_args[] = { 0x08, 0x1a, 0x70, 0x47 };
    const uint8_t return_sum[] = {
        0x05, 0x20, /* mov r0, #5 */
        0x07, 0x30, /* add r0, #7 */
        0x70, 0x47  /* bx lr */
    };

    /* Thumb-1 can allocate only r0-r7; AAPCS requires preserving r4-r7. */
    {
        uint16_t saved = 0xffffu;
        assert(thumb1_codegen_callee_saved_mask(0x00ffu, &saved));
        assert(saved == 0x00f0u);
        assert(thumb1_codegen_callee_saved_mask(0x000fu, &saved));
        assert(saved == 0);
        assert(thumb1_codegen_callee_saved_mask(0x0055u, &saved));
        assert(saved == 0x0050u);
        assert(!thumb1_codegen_callee_saved_mask(0x0100u, &saved));
        assert(!thumb1_codegen_callee_saved_mask(0x0001u, NULL));
    }

    /* Reserved frame slots are patched after allocation is known. */
    {
        uint8_t prologue[8], epilogue[8], before[8];
        memset(prologue, 0xa5, sizeof(prologue));
        memset(epilogue, 0x5a, sizeof(epilogue));
        assert(thumb1_codegen_patch_allocated_frame(
                   prologue, sizeof(prologue), epilogue, sizeof(epilogue),
                   0x0090u, 0) == 1);
        assert(prologue[0] == 0x90 && prologue[1] == 0xb5); /* push {r4,r7,lr} */
        assert(prologue[2] == 0x81 && prologue[3] == 0xb0); /* sub sp, #4 */
        assert(prologue[4] == 0xc0 && prologue[5] == 0x46);
        assert(prologue[6] == 0xc0 && prologue[7] == 0x46);
        assert(epilogue[0] == 0x01 && epilogue[1] == 0xb0); /* add sp, #4 */
        assert(epilogue[2] == 0x90 && epilogue[3] == 0xbd); /* pop {r4,r7,pc} */
        assert(epilogue[4] == 0xc0 && epilogue[5] == 0x46);
        assert(epilogue[6] == 0xc0 && epilogue[7] == 0x46);

        memcpy(before, prologue, sizeof(before));
        assert(!thumb1_codegen_patch_allocated_frame(
                   prologue, sizeof(prologue), prologue + 2, sizeof(prologue) - 2,
                   0x0090u, 0));
        assert(memcmp(prologue, before, sizeof(before)) == 0);
        assert(!thumb1_codegen_patch_allocated_frame(
                   prologue, sizeof(prologue), epilogue, 2, 0x0090u, 0));
        assert(memcmp(prologue, before, sizeof(before)) == 0);
        memset(prologue, 0xa5, sizeof(prologue));
        assert(!thumb1_codegen_patch_allocated_frame(
                   prologue, 7, epilogue, sizeof(epilogue), 0x0090u, 0));
        assert(prologue[0] == 0xa5 && prologue[7] == 0xa5);
        assert(!thumb1_codegen_patch_allocated_frame(
                   prologue, sizeof(prologue), epilogue, sizeof(epilogue),
                   0x0100u, 0));
        assert(prologue[0] == 0xa5 && prologue[7] == 0xa5);
        /* Alignment padding must not wrap a near-UINT_MAX frame. */
        assert(!thumb1_codegen_patch_allocated_frame(
                   prologue, sizeof(prologue), epilogue, sizeof(epilogue),
                   0x0010u, UINT_MAX - 3u));
        assert(prologue[0] == 0xa5 && prologue[7] == 0xa5);
        assert(epilogue[0] == 0x5a && epilogue[7] == 0x5a);
    }

    /* Allocation-driven frames preserve used callee-saved registers. */
    {
        uint8_t frame[16];
        assert(thumb1_codegen_prologue_for_allocated(
                   frame, sizeof(frame), 0x0081u, 0) == 2);
        assert(frame[0] == 0x80 && frame[1] == 0xb5); /* push {r7,lr} */
        assert(thumb1_codegen_epilogue_for_allocated(
                   frame, sizeof(frame), 0x0081u, 0) == 2);
        assert(frame[0] == 0x80 && frame[1] == 0xbd); /* pop {r7,pc} */
        assert(thumb1_codegen_prologue_for_allocated(
                   frame, sizeof(frame), 0x000fu, 0) == 2);
        assert(frame[0] == 0x00 && frame[1] == 0xb5); /* push {lr} */
        assert(thumb1_codegen_epilogue_for_allocated(
                   frame, sizeof(frame), 0x000fu, 0) == 2);
        assert(frame[0] == 0x00 && frame[1] == 0xbd); /* pop {pc} */
        assert(thumb1_codegen_prologue_for_allocated(
                   frame, sizeof(frame), 0x0100u, 0) == 0);
        assert(thumb1_codegen_epilogue_for_allocated(
                   frame, sizeof(frame), 0x0100u, 0) == 0);
    }

    memset(code, 0xcc, sizeof(code));
    assert(thumb1_codegen_return_imm8(code, sizeof(code), 42) == 4);
    assert(memcmp(code, return_42, sizeof(return_42)) == 0);
    assert(thumb1_codegen_return_imm8(code, 3, 42) == 0);
    assert(thumb1_codegen_return_imm8(code, sizeof(code), 256) == 0);

    /* Full-width constants use an inline aligned PC-relative literal. */
    {
        const uint8_t return_wide[] = {
            0x00, 0x48, /* ldr r0, [pc, #0] */
            0x70, 0x47, /* bx lr */
            0x78, 0x56, 0x34, 0x12 /* literal 0x12345678 */
        };
        assert(thumb1_codegen_return_imm32(code, sizeof(code), 0x7f) == 4);
        assert(code[0] == 0x7f && code[1] == 0x20);
        assert(code[2] == 0x70 && code[3] == 0x47);
        assert(thumb1_codegen_return_imm32(code, sizeof(code), 0x12345678u) == 8);
        assert(memcmp(code, return_wide, sizeof(return_wide)) == 0);
        assert(thumb1_codegen_return_imm32(code, 7, 0x12345678u) == 0);
    }

    assert(thumb1_codegen_return_reg(code, sizeof(code), 3) == 4);
    assert(memcmp(code, return_r3, sizeof(return_r3)) == 0);
    assert(thumb1_codegen_return_reg(code, sizeof(code), 0) == 2);
    assert(memcmp(code, return_r0, sizeof(return_r0)) == 0);
    assert(thumb1_codegen_return_reg(code, sizeof(code), 8) == 0);
    assert(thumb1_codegen_return_reg(code, 1, 0) == 0);

    assert(thumb1_codegen_return_sum_args(code, sizeof(code)) == 4);
    assert(memcmp(code, return_sum_args, sizeof(return_sum_args)) == 0);
    assert(thumb1_codegen_return_sum_args(code, 3) == 0);
    assert(thumb1_codegen_return_equal_args(code, 11) == 0);
    assert(thumb1_codegen_return_compare_args(code, sizeof(code), 1) == 12);
    assert(code[2] == 0x01 && code[3] == 0xd1); /* BNE */
    assert(thumb1_codegen_return_compare_args(code, sizeof(code), 10) == 12);
    assert(code[2] == 0x01 && code[3] == 0xda); /* BGE */
    assert(thumb1_codegen_return_compare_args(code, sizeof(code), 14) == 0);
    /* All fourteen legal condition codes use the expected branch opcode. */
    {
        unsigned condition;
        for (condition = 0; condition < 14; ++condition) {
            assert(thumb1_codegen_return_compare_args(
                       code, sizeof(code), condition) == 12);
            assert(code[0] == 0x88 && code[1] == 0x42); /* cmp r0, r1 */
            assert(code[2] == 0x01);
            assert(code[3] == (uint8_t)(0xd0u | (condition << 4)));
            assert(code[4] == 0x00 && code[5] == 0x20);
            assert(code[6] == 0x70 && code[7] == 0x47);
            assert(code[8] == 0x01 && code[9] == 0x20);
            assert(code[10] == 0x70 && code[11] == 0x47);
        }
    }
    {
        const uint8_t compare_imm[] = {
            0x2a, 0x28, /* cmp r0, #42 */
            0x01, 0xd0, /* beq true case */
            0x00, 0x20, 0x70, 0x47,
            0x01, 0x20, 0x70, 0x47
        };
        assert(thumb1_codegen_return_compare_imm8(code, sizeof(code), 42, 0) == 12);
        assert(memcmp(code, compare_imm, sizeof(compare_imm)) == 0);
        assert(thumb1_codegen_return_compare_imm8(code, sizeof(code), 255, 13) == 12);
        assert(code[0] == 0xff && code[1] == 0x28);
        assert(code[2] == 0x01 && code[3] == 0xdd); /* BLE */
        assert(thumb1_codegen_return_compare_imm8(code, sizeof(code), 256, 0) == 0);
        assert(thumb1_codegen_return_compare_imm8(code, sizeof(code), 1, 14) == 0);
        assert(thumb1_codegen_return_compare_imm8(code, 11, 1, 0) == 0);

        /* Every imm8 and every legal Thumb condition must lower exactly. */
        {
            unsigned imm, cond;
            for (imm = 0; imm <= 255; ++imm) {
                for (cond = 0; cond < 14; ++cond) {
                    assert(thumb1_codegen_return_compare_imm8(
                               code, sizeof(code), imm, cond) == 12);
                    assert(code[0] == (uint8_t)imm && code[1] == 0x28);
                    assert(code[2] == 0x01);
                    assert(code[3] == (uint8_t)(0xd0u | (cond << 4)));
                    assert(code[4] == 0x00 && code[5] == 0x20);
                    assert(code[6] == 0x70 && code[7] == 0x47);
                    assert(code[8] == 0x01 && code[9] == 0x20);
                    assert(code[10] == 0x70 && code[11] == 0x47);
                }
            }
        }
    }
    assert(thumb1_codegen_return_compare_args(code, 11, 0) == 0);
    assert(thumb1_codegen_return_equal_args(code, 12) == 12);
    assert(memcmp(code, return_equal_args, sizeof(return_equal_args)) == 0);
    assert(thumb1_codegen_return_binary_args(code, sizeof(code), 1) == 4);
    assert(memcmp(code, return_sub_args, sizeof(return_sub_args)) == 0);
    assert(thumb1_codegen_return_binary_args(code, sizeof(code), 2) == 4);
    assert(code[0] == 0x08 && code[1] == 0x40);
    assert(thumb1_codegen_return_binary_args(code, sizeof(code), 6) == 4);
    assert(code[0] == 0x88 && code[1] == 0x43);
    assert(thumb1_codegen_return_binary_args(code, sizeof(code), 7) == 0);

    /* Register-parameterized ALU lowering for TCC's operation selector. */
    {
        uint16_t instruction = 0;
        assert(thumb1_codegen_alu_reg(&instruction, 0, 2, 3));
        assert(instruction == 0x18d2); /* adds r2, r3 */
        assert(thumb1_codegen_alu_reg(&instruction, 1, 4, 5));
        assert(instruction == 0x1b64); /* subs r4, r5 */
        assert(thumb1_codegen_alu_reg(&instruction, 2, 0, 1));
        assert(instruction == 0x4008); /* ands r0, r1 */
        assert(thumb1_codegen_alu_reg(&instruction, 3, 0, 1));
        assert(instruction == 0x4048); /* eors r0, r1 */
        assert(thumb1_codegen_alu_reg(&instruction, 4, 0, 1));
        assert(instruction == 0x4308); /* orrs r0, r1 */
        assert(thumb1_codegen_alu_reg(&instruction, 5, 0, 1));
        assert(instruction == 0x4348); /* muls r0, r1 */
        assert(thumb1_codegen_alu_reg(&instruction, 6, 0, 1));
        assert(instruction == 0x4388); /* bics r0, r1 */
        assert(!thumb1_codegen_alu_reg(&instruction, 7, 0, 1));
        assert(!thumb1_codegen_alu_reg(&instruction, 0, 8, 1));
        assert(!thumb1_codegen_alu_reg(&instruction, 0, 0, 8));
        assert(!thumb1_codegen_alu_reg(NULL, 0, 0, 1));
        assert(thumb1_codegen_shift_reg(&instruction, 0, 0, 1));
        assert(instruction == 0x4088); /* lsls r0, r1 */
        assert(thumb1_codegen_shift_reg(&instruction, 1, 0, 1));
        assert(instruction == 0x40c8); /* lsrs r0, r1 */
        assert(thumb1_codegen_shift_reg(&instruction, 2, 0, 1));
        assert(instruction == 0x4108); /* asrs r0, r1 */
        assert(!thumb1_codegen_shift_reg(&instruction, 3, 0, 1));
        assert(!thumb1_codegen_shift_reg(&instruction, 0, 8, 1));
        assert(!thumb1_codegen_shift_reg(&instruction, 0, 0, 8));
        assert(!thumb1_codegen_shift_reg(NULL, 0, 0, 1));
    }

    /* Variable shifts: r0 is value, r1 is shift count. */
    assert(thumb1_codegen_return_shift_args(code, sizeof(code), 0) == 4);
    assert(code[0] == 0x88 && code[1] == 0x40); /* lsl r0, r1 */
    assert(thumb1_codegen_return_shift_args(code, sizeof(code), 1) == 4);
    assert(code[0] == 0xc8 && code[1] == 0x40); /* lsr r0, r1 */
    assert(thumb1_codegen_return_shift_args(code, sizeof(code), 2) == 4);
    assert(code[0] == 0x08 && code[1] == 0x41); /* asr r0, r1 */
    assert(thumb1_codegen_return_shift_args(code, sizeof(code), 3) == 4);
    assert(code[0] == 0xc8 && code[1] == 0x41); /* ror r0, r1 */
    assert(thumb1_codegen_return_shift_args(code, sizeof(code), 4) == 0);
    assert(thumb1_codegen_return_unary(code, sizeof(code), 0) == 4);
    assert(code[0] == 0x40 && code[1] == 0x42); /* neg r0, r0 */
    assert(thumb1_codegen_return_unary(code, sizeof(code), 1) == 4);
    assert(code[0] == 0xc0 && code[1] == 0x43); /* mvn r0, r0 */
    assert(thumb1_codegen_return_unary(code, sizeof(code), 2) == 0);

    /* Indexed loads: base r0, byte offset r1. */
    assert(thumb1_codegen_return_load_indexed_args(code, sizeof(code), 4, 0) == 4);
    assert(code[0] == 0x40 && code[1] == 0x52); /* ldr r0, [r0, r1] */
    assert(thumb1_codegen_return_load_indexed_args(code, sizeof(code), 1, 0) == 4);
    assert(code[0] == 0x40 && code[1] == 0x5c); /* ldrb r0, [r0, r1] */
    assert(thumb1_codegen_return_load_indexed_args(code, sizeof(code), 1, 1) == 4);
    assert(code[0] == 0x40 && code[1] == 0x56); /* ldsb r0, [r0, r1] */
    assert(thumb1_codegen_return_load_indexed_args(code, sizeof(code), 2, 1) == 4);
    assert(code[0] == 0x40 && code[1] == 0x5e); /* ldsh r0, [r0, r1] */
    assert(thumb1_codegen_return_load_indexed_args(code, sizeof(code), 4, 1) == 0);
    assert(thumb1_codegen_return_load_indexed_args(code, 3, 4, 0) == 0);
    assert(thumb1_codegen_return_store_indexed_args(code, sizeof(code), 4) == 6);
    assert(code[0] == 0x42 && code[1] == 0x50); /* str r2, [r0, r1] */
    assert(code[2] == 0x10 && code[3] == 0x00); /* mov r0, r2 */
    assert(code[4] == 0x70 && code[5] == 0x47);
    assert(thumb1_codegen_return_store_indexed_args(code, sizeof(code), 3) == 0);
    assert(thumb1_codegen_return_store_indexed_args(code, 5, 4) == 0);

    /* Save r4/r5/LR (12 bytes): 4-byte local request pads to 12,
       keeping SP 8-byte aligned across calls. */
    assert(thumb1_codegen_prologue(code, sizeof(code), 0x30, 4) == 4);
    assert(code[0] == 0x30 && code[1] == 0xb5); /* push {r4,r5,lr} */
    assert(code[2] == 0x83 && code[3] == 0xb0); /* sub sp, #12 */
    assert(thumb1_codegen_epilogue(code, sizeof(code), 0x30, 4) == 4);
    assert(code[0] == 0x03 && code[1] == 0xb0); /* add sp, #12 */
    assert(code[2] == 0x30 && code[3] == 0xbd); /* pop {r4,r5,pc} */
    assert(thumb1_codegen_prologue(code, sizeof(code), 0, 0) == 2);
    assert(code[0] == 0x00 && code[1] == 0xb5); /* push {lr} */
    assert(thumb1_codegen_epilogue(code, sizeof(code), 0, 0) == 2);
    assert(code[0] == 0x00 && code[1] == 0xbd); /* pop {pc} */
    assert(thumb1_codegen_prologue(code, sizeof(code), 0, 1) == 0);
    assert(thumb1_codegen_prologue(code, sizeof(code), 0, 2) == 0);
    assert(thumb1_codegen_prologue(code, sizeof(code), 0, 3) == 0);
    assert(thumb1_codegen_epilogue(code, sizeof(code), 0, 5) == 0);
    assert(thumb1_codegen_prologue(code, sizeof(code), 0, 509) == 0);
    assert(thumb1_codegen_prologue(code, sizeof(code), 0, 0xffffffffu) == 0);
    assert(thumb1_codegen_prologue(code, 2, 0x30, 4) == 0);
    assert(thumb1_codegen_prologue(code, sizeof(code), 0x100, 0) == 0);

    /* Large frames are split into legal <=508-byte SP adjustments. */
    {
        uint8_t large[32];
        size_t prologue, epilogue;
        /* 600 local bytes + 4 bytes of alignment padding = 604. */
        prologue = thumb1_codegen_prologue(large, sizeof(large), 0, 600);
        assert(prologue == 6);
        assert(large[0] == 0x00 && large[1] == 0xb5); /* push {lr} */
        assert(large[2] == 0x7f && large[3] == 0xb0); /* sub sp, #508 */
        assert(large[4] == 0x18 && large[5] == 0xb0); /* sub sp, #96 */
        assert(thumb1_codegen_prologue(large, 5, 0, 600) == 0);
        epilogue = thumb1_codegen_epilogue(large, sizeof(large), 0, 600);
        assert(epilogue == 6);
        assert(large[0] == 0x18 && large[1] == 0xb0); /* add sp, #96 */
        assert(large[2] == 0x7f && large[3] == 0xb0); /* add sp, #508 */
        assert(large[4] == 0x00 && large[5] == 0xbd); /* pop {pc} */
        assert(thumb1_codegen_epilogue(large, 5, 0, 600) == 0);
        assert(thumb1_codegen_prologue(large, sizeof(large), 0, 0xfffffffcu) == 0);
    }

    /* Multi-block label/fixup flow, including a backward edge. */
    {
        Thumb1Label loop, exit_label, unbound;
        Thumb1BranchFixup to_loop, to_exit;
        size_t used = 0;
        thumb1_codegen_label_init(&loop);
        thumb1_codegen_label_init(&exit_label);
        thumb1_codegen_label_init(&unbound);
        to_loop.instruction_offset = 0;
        to_loop.condition = -1;
        assert(!thumb1_codegen_resolve_branch(code, sizeof(code), &to_loop, &loop));
        assert(thumb1_codegen_bind_label(&loop, used, sizeof(code)));
        assert(thumb1_codegen_emit_branch(code, sizeof(code), &used, 0, &to_exit));
        assert(thumb1_codegen_emit_branch(code, sizeof(code), &used, -1, &to_loop));
        assert(thumb1_codegen_bind_label(&exit_label, used, sizeof(code)));
        assert(thumb1_codegen_resolve_branch(code, used, &to_exit, &exit_label));
        assert(thumb1_codegen_resolve_branch(code, used, &to_loop, &loop));
        assert(code[0] == 0x00 && code[1] == 0xd0);
        assert(code[2] == 0xfd && code[3] == 0xe7);
        assert(!thumb1_codegen_bind_label(&exit_label, used, sizeof(code)));
        assert(!thumb1_codegen_resolve_branch(code, used, &to_exit, &unbound));
        assert(!thumb1_codegen_emit_branch(code, sizeof(code), &used, 14, &to_exit));
    }

    /* The label resolver rejects stale or mismatched branch fixups. */
    {
        Thumb1Label target;
        Thumb1BranchFixup fixup;
        uint8_t guarded[8], before[8];
        thumb1_codegen_label_init(&target);
        memset(guarded, 0xa5, sizeof(guarded));
        guarded[0] = 0x00; guarded[1] = 0xe0; /* unconditional B placeholder */
        memcpy(before, guarded, sizeof(guarded));
        fixup.instruction_offset = 0;
        fixup.condition = 0; /* forged BEQ fixup at a B site */
        assert(thumb1_codegen_bind_label(&target, 4, sizeof(guarded)));
        assert(!thumb1_codegen_resolve_branch(guarded, sizeof(guarded),
                                               &fixup, &target));
        assert(memcmp(guarded, before, sizeof(guarded)) == 0);
        fixup.condition = -1;
        guarded[0] = 0x00; guarded[1] = 0x46; /* unrelated MOV */
        memcpy(before, guarded, sizeof(guarded));
        assert(!thumb1_codegen_resolve_branch(guarded, sizeof(guarded),
                                               &fixup, &target));
        assert(memcmp(guarded, before, sizeof(guarded)) == 0);
        /* A correctly typed fixup resolves and cannot be replayed as a branch. */
        guarded[0] = 0x00; guarded[1] = 0xe0;
        assert(thumb1_codegen_resolve_branch(guarded, sizeof(guarded),
                                              &fixup, &target));
        memcpy(before, guarded, sizeof(guarded));
        assert(!thumb1_codegen_resolve_branch(guarded, sizeof(guarded),
                                               &fixup, &target));
        assert(memcmp(guarded, before, sizeof(guarded)) == 0);
    }

    /* ARMv4T BL call fixups support forward and backward Thumb calls. */
    {
        Thumb1Label callee, entry;
        Thumb1CallFixup forward_call, backward_call;
        size_t used = 0;
        thumb1_codegen_label_init(&callee);
        thumb1_codegen_label_init(&entry);
        assert(thumb1_codegen_emit_call(code, sizeof(code), &used, &forward_call));
        assert(used == 4);
        assert(!thumb1_codegen_resolve_call(code, used, &forward_call, &callee));
        /* Four bytes of intervening code; target is at offset eight. */
        code[4] = 0xc0; code[5] = 0x46;
        code[6] = 0xc0; code[7] = 0x46;
        assert(thumb1_codegen_bind_label(&callee, 8, sizeof(code)));
        used = 8;
        assert(thumb1_codegen_emit_call(code, sizeof(code), &used, &backward_call));
        assert(used == 12);
        assert(thumb1_codegen_bind_label(&entry, 0, sizeof(code)));
        assert(thumb1_codegen_resolve_call(code, used, &forward_call, &callee));
        assert(thumb1_codegen_resolve_call(code, used, &backward_call, &entry));
        assert(code[0] == 0x00 && code[1] == 0xf0);
        assert(code[2] == 0x02 && code[3] == 0xf8);
        assert(code[8] == 0xff && code[9] == 0xf7);
        assert(code[10] == 0xfa && code[11] == 0xff);
        assert(!thumb1_codegen_resolve_call(code, 10, &backward_call, &entry));
        assert(!thumb1_codegen_emit_call(code, 12, &used, &backward_call));
    }

    /* A non-leaf wrapper preserves LR and maintains 8-byte call alignment. */
    {
        Thumb1Label callee;
        Thumb1CallFixup call;
        size_t used = 0;
        thumb1_codegen_label_init(&callee);
        assert(thumb1_codegen_emit_call_wrapper(code, sizeof(code), &used, &call));
        assert(used == 8 && call.instruction_offset == 2);
        assert(code[0] == 0x10 && code[1] == 0xb5); /* push {r4,lr} */
        assert(code[2] == 0x00 && code[3] == 0xf0);
        assert(code[4] == 0x00 && code[5] == 0xf8); /* placeholder BL */
        assert(code[6] == 0x10 && code[7] == 0xbd); /* pop {r4,pc} */
        assert(thumb1_codegen_bind_label(&callee, 8, sizeof(code)));
        assert(thumb1_codegen_resolve_call(code, used, &call, &callee));
        assert(code[2] == 0x00 && code[3] == 0xf0);
        assert(code[4] == 0x00 && code[5] == 0xf8);
        assert(!thumb1_codegen_emit_call_wrapper(code, 7, &used, &call));
    }

    /* General framed call: save r4/r5/LR, reserve aligned locals, call, restore. */
    {
        Thumb1Label callee;
        Thumb1CallFixup call;
        size_t used = 0;
        thumb1_codegen_label_init(&callee);
        memset(code, 0xa5, sizeof(code));
        call.instruction_offset = 99;
        assert(!thumb1_codegen_emit_framed_call(code, 11, &used,
                                                0x30, 4, &call));
        assert(used == 0 && call.instruction_offset == 99);
        {
            size_t i;
            for (i = 0; i < sizeof(code); ++i)
                assert(code[i] == 0xa5);
        }
        assert(thumb1_codegen_emit_framed_call(code, sizeof(code), &used,
                                               0x30, 4, &call));
        assert(used == 12 && call.instruction_offset == 4);
        assert(code[0] == 0x30 && code[1] == 0xb5); /* push {r4,r5,lr} */
        assert(code[2] == 0x83 && code[3] == 0xb0); /* sub sp, #12 */
        assert(code[4] == 0x00 && code[5] == 0xf0);
        assert(code[6] == 0x00 && code[7] == 0xf8); /* BL placeholder */
        assert(code[8] == 0x03 && code[9] == 0xb0); /* add sp, #12 */
        assert(code[10] == 0x30 && code[11] == 0xbd); /* pop {r4,r5,pc} */
        assert(thumb1_codegen_bind_label(&callee, 12, sizeof(code)));
        assert(thumb1_codegen_resolve_call(code, used, &call, &callee));
        assert(!thumb1_codegen_emit_framed_call(code, sizeof(code), &used,
                                                0, 509, &call));
    }
    /* Framed calls compose multi-instruction stack adjustments too. */
    {
        uint8_t large[32];
        Thumb1CallFixup call;
        size_t used = 0;
        memset(large, 0, sizeof(large));
        assert(thumb1_codegen_emit_framed_call(large, sizeof(large), &used,
                                               0, 600, &call));
        assert(used == 16 && call.instruction_offset == 6);
        assert(large[0] == 0x00 && large[1] == 0xb5); /* push {lr} */
        assert(large[2] == 0x7f && large[3] == 0xb0); /* sub sp, #508 */
        assert(large[4] == 0x18 && large[5] == 0xb0); /* sub sp, #96 */
        assert(large[6] == 0x00 && large[7] == 0xf0); /* BL */
        assert(large[8] == 0x00 && large[9] == 0xf8);
        assert(large[10] == 0x18 && large[11] == 0xb0); /* add sp, #96 */
        assert(large[12] == 0x7f && large[13] == 0xb0); /* add sp, #508 */
        assert(large[14] == 0x00 && large[15] == 0xbd); /* pop {pc} */
    }

    /* PC-relative literal/ADR fixups use Align(instruction + 4, 4). */
    memset(code, 0, sizeof(code));
    code[0] = 0x00; code[1] = 0x48; /* ldr r0, [pc, #0] */
    code[4] = 0x00; code[5] = 0xbf; code[6] = 0x00; code[7] = 0xbf;
    code[8] = 0x78; code[9] = 0x56; code[10] = 0x34; code[11] = 0x12;
    assert(thumb1_codegen_patch_ldr_literal(code, 12, 0, 8));
    assert(code[0] == 0x01 && code[1] == 0x48); /* +4 bytes */
    assert(!thumb1_codegen_patch_ldr_literal(code, 12, 0, 4)); /* before PC */
    assert(code[0] == 0x01 && code[1] == 0x48); /* failed patch is atomic */
    code[2] = 0x00; code[3] = 0xa0; /* adr r0, [pc, #0] */
    assert(thumb1_codegen_patch_adr(code, 12, 2, 8));
    assert(code[2] == 0x01 && code[3] == 0xa0);
    assert(!thumb1_codegen_patch_adr(code, 12, 2, 7));
    assert(code[2] == 0x01 && code[3] == 0xa0);
    assert(!thumb1_codegen_patch_ldr_literal(code, 12, 2, 8)); /* wrong opcode */
    assert(!thumb1_codegen_patch_ldr_literal(code, 11, 0, 8)); /* truncated pool */
    assert(!thumb1_codegen_patch_adr(code, 12, 3, 8)); /* misaligned site */

    /* Multiple pending loads share one branch-protected literal pool. */
    {
        uint8_t multi[32];
        Thumb1LiteralFixup refs[3];
        size_t used = 0;
        assert(thumb1_codegen_emit_literal_load(multi, sizeof(multi), &used,
                                                 0, 0x11223344u, &refs[0]));
        assert(thumb1_codegen_emit_literal_load(multi, sizeof(multi), &used,
                                                 1, 0xaabbccddu, &refs[1]));
        assert(thumb1_codegen_emit_literal_load(multi, sizeof(multi), &used,
                                                 2, 0x11223344u, &refs[2]));
        assert(used == 6);
        assert(thumb1_codegen_resolve_literal_pool(multi, sizeof(multi),
                                                    &used, refs, 3));
        assert(used == 16); /* branch + alignment NOP + two unique words */
        assert(multi[6] == 0x03 && multi[7] == 0xe0); /* skip 8-byte pool */
        assert(multi[8] == 0xc0 && multi[9] == 0x46);
        assert(multi[10] == 0x44 && multi[11] == 0x33 &&
               multi[12] == 0x22 && multi[13] == 0x11);
        assert(multi[14] == 0xdd && multi[15] == 0xcc);
        assert(multi[0] == 0x01 && multi[1] == 0x48); /* literal #0 */
        assert(multi[2] == 0x01 && multi[3] == 0x49); /* literal #1 */
        assert(multi[4] == 0x00 && multi[5] == 0x4a); /* dedup #0 */
    }

    /* Literal-pool fixup lists reject duplicate and misaligned sites atomically. */
    {
        uint8_t guarded[24], before[24];
        Thumb1LiteralFixup refs[2];
        size_t used = 0;
        memset(guarded, 0xa5, sizeof(guarded));
        assert(thumb1_codegen_emit_literal_load(guarded, sizeof(guarded),
                                                 &used, 0, 0x11111111u, &refs[0]));
        assert(thumb1_codegen_emit_literal_load(guarded, sizeof(guarded),
                                                 &used, 1, 0x22222222u, &refs[1]));
        memcpy(before, guarded, sizeof(guarded));
        refs[1].instruction_offset = refs[0].instruction_offset;
        assert(!thumb1_codegen_resolve_literal_pool(guarded, sizeof(guarded),
                                                     &used, refs, 2));
        assert(used == 4 && memcmp(guarded, before, sizeof(guarded)) == 0);
        refs[1].instruction_offset = refs[0].instruction_offset + 1;
        assert(!thumb1_codegen_resolve_literal_pool(guarded, sizeof(guarded),
                                                     &used, refs, 2));
        assert(used == 4 && memcmp(guarded, before, sizeof(guarded)) == 0);
        refs[1].instruction_offset = refs[0].instruction_offset + 2;
        refs[1].value = refs[0].value;
        assert(thumb1_codegen_resolve_literal_pool(guarded, sizeof(guarded),
                                                    &used, refs, 2));
        assert(used == 12); /* duplicate values still share one pool word */
    }

    /* Deferred BL resolution only patches a genuine ARMv4T BL pair. */
    {
        uint8_t calls[16];
        Thumb1CallFixup call;
        Thumb1Label target;
        size_t used = 0;
        memset(calls, 0xa5, sizeof(calls));
        thumb1_codegen_label_init(&target);
        assert(thumb1_codegen_emit_call(calls, sizeof(calls), &used, &call));
        assert(used == 4 && calls[0] == 0x00 && calls[1] == 0xf0 &&
               calls[2] == 0x00 && calls[3] == 0xf8);
        assert(thumb1_codegen_bind_label(&target, 8, 8));
        assert(thumb1_codegen_resolve_call(calls, used, &call, &target));
        assert(calls[0] == 0x00 && calls[1] == 0xf0 &&
               calls[2] == 0x02 && calls[3] == 0xf8);
        calls[0] = 0x00; calls[1] = 0xe0;
        calls[2] = 0x00; calls[3] = 0xe0;
        assert(!thumb1_codegen_resolve_call(calls, used, &call, &target));
        assert(calls[0] == 0x00 && calls[1] == 0xe0 &&
               calls[2] == 0x00 && calls[3] == 0xe0);
        /* Each halfword is independently validated; neither partial pair
           may be modified when the other half is malformed. */
        calls[0] = 0x00; calls[1] = 0xe0;
        calls[2] = 0x00; calls[3] = 0xf8;
        assert(!thumb1_codegen_resolve_call(calls, used, &call, &target));
        assert(calls[0] == 0x00 && calls[1] == 0xe0 &&
               calls[2] == 0x00 && calls[3] == 0xf8);
        calls[0] = 0x00; calls[1] = 0xf0;
        calls[2] = 0x00; calls[3] = 0xe0;
        assert(!thumb1_codegen_resolve_call(calls, used, &call, &target));
        assert(calls[0] == 0x00 && calls[1] == 0xf0 &&
               calls[2] == 0x00 && calls[3] == 0xe0);
        /* A fixup pointing into the final halfword is rejected safely. */
        call.instruction_offset = 2;
        assert(!thumb1_codegen_resolve_call(calls, used, &call, &target));
        call.instruction_offset = 0;
    }

    /* Label fixups: offsets are relative to the start of the code buffer. */
    memset(code, 0, sizeof(code));
    code[2] = 0x00; code[3] = 0xd0; /* placeholder BEQ */
    assert(thumb1_codegen_patch_branch(code, 12, 2, 8, 0));
    assert(code[2] == 0x01 && code[3] == 0xd0); /* BEQ forward */
    code[8] = 0x00; code[9] = 0xe0; /* placeholder B */
    assert(thumb1_codegen_patch_branch(code, 12, 8, 2, -1));
    assert(code[8] == 0xfb && code[9] == 0xe7); /* B backward */
    assert(!thumb1_codegen_patch_branch(code, 12, 2, 8, 14));
    assert(!thumb1_codegen_patch_branch(code, 12, 3, 8, 0));
    assert(!thumb1_codegen_patch_branch(code, 12, 2, 13, 0));
    assert(!thumb1_codegen_patch_branch(code, 12, 12, 8, 0));
    assert(!thumb1_codegen_patch_branch(code, 12, 2, 8, -2));
    assert(code[2] == 0x01 && code[3] == 0xd0); /* failures don't mutate */
    /* A fixup cannot overwrite an unrelated instruction or wrong condition. */
    code[2] = 0x00; code[3] = 0x46; /* MOV r0,r0 */
    assert(!thumb1_codegen_patch_branch(code, 12, 2, 8, 0));
    assert(code[2] == 0x00 && code[3] == 0x46);
    code[2] = 0x00; code[3] = 0xd1; /* BNE, not BEQ */
    assert(!thumb1_codegen_patch_branch(code, 12, 2, 8, 0));
    assert(code[2] == 0x00 && code[3] == 0xd1);

    /* Deferred literal-pool placement aligns data and patches the load. */
    {
        uint8_t pool[16];
        Thumb1LiteralFixup literal;
        size_t used = 0;
        memset(pool, 0xa5, sizeof(pool));
        assert(thumb1_codegen_emit_literal_load(pool, sizeof(pool), &used,
                                                 3, 0x89abcdefu, &literal));
        assert(used == 2 && literal.instruction_offset == 0);
        /* Pool resolution inserts a branch-around before the literal. */
        assert(thumb1_codegen_resolve_literal_load(pool, sizeof(pool),
                                                    &used, &literal));
        assert(used == 8);
        assert(pool[0] == 0x00 && pool[1] == 0x4b); /* ldr r3, [pc, #0] */
        assert(pool[2] == 0x01 && pool[3] == 0xe0); /* branch over word */
        assert(pool[4] == 0xef && pool[5] == 0xcd);
        assert(pool[6] == 0xab && pool[7] == 0x89);
        /* A stream ending at offset four needs a NOP after its branch. */
        used = 4;
        pool[2] = 0x00; pool[3] = 0x48;
        assert(thumb1_codegen_emit_literal_load(pool, sizeof(pool), &used,
                                                 0, 0x12345678u, &literal));
        assert(thumb1_codegen_resolve_literal_load(pool, sizeof(pool),
                                                    &used, &literal));
        assert(used == 12 && pool[4] == 0x00 && pool[5] == 0x48);
        assert(pool[6] == 0x01 && pool[7] == 0xe0);
        /* Insufficient capacity leaves the entire destination unchanged. */
        used = 0;
        assert(thumb1_codegen_emit_literal_load(pool, sizeof(pool), &used,
                                                 0, 0xfeedfaceu, &literal));
        pool[2] = 0xa5; pool[3] = 0xa5;
        assert(!thumb1_codegen_resolve_literal_load(pool, 7, &used,
                                                     &literal));
        assert(used == 2 && pool[0] == 0x00 && pool[1] == 0x48 &&
               pool[2] == 0xa5 && pool[3] == 0xa5);
    }

    assert(thumb1_codegen_return_sum_imm8(code, sizeof(code), 5, 7) == 6);
    assert(memcmp(code, return_sum, sizeof(return_sum)) == 0);
    assert(thumb1_codegen_return_sum_imm8(code, 5, 5, 7) == 0);
    assert(thumb1_codegen_return_sum_imm8(code, sizeof(code), 256, 7) == 0);
    assert(thumb1_codegen_return_sum_imm8(code, sizeof(code), 5, 256) == 0);

    /* SP-relative local word accesses append one validated Thumb instruction. */
    {
        uint8_t locals[8];
        size_t used = 0;
        memset(locals, 0xa5, sizeof(locals));
        assert(thumb1_codegen_emit_sp_word_access(locals, sizeof(locals),
                                                   &used, 1, 0, 12));
        assert(used == 2 && locals[0] == 0x03 && locals[1] == 0x98);
        assert(thumb1_codegen_emit_sp_word_access(locals, sizeof(locals),
                                                   &used, 0, 7, 1020));
        assert(used == 4 && locals[2] == 0xff && locals[3] == 0x97);
        assert(!thumb1_codegen_emit_sp_word_access(locals, sizeof(locals),
                                                    &used, 1, 8, 0));
        assert(!thumb1_codegen_emit_sp_word_access(locals, sizeof(locals),
                                                    &used, 1, 0, 1024));
        assert(!thumb1_codegen_emit_sp_word_access(locals, sizeof(locals),
                                                    &used, 1, 0, 2));
        assert(!thumb1_codegen_emit_sp_word_access(locals, 4, &used,
                                                    0, 0, 0));
        assert(used == 4 && locals[4] == 0xa5);
    }

    /* A complete stack-local round trip uses frame and SP access emitters. */
    {
        const uint8_t local_round_trip[] = {
            0x00, 0xb5, /* push {lr} */
            0x81, 0xb0, /* sub sp, #4 */
            0x00, 0x90, /* str r0, [sp, #0] */
            0x00, 0x98, /* ldr r0, [sp, #0] */
            0x01, 0xb0, /* add sp, #4 */
            0x00, 0xbd  /* pop {pc} */
        };
        uint8_t local_code[16];
        memset(local_code, 0xcc, sizeof(local_code));
        assert(thumb1_codegen_return_local_word_arg(local_code,
                                                     sizeof(local_code)) == sizeof(local_round_trip));
        assert(memcmp(local_code, local_round_trip, sizeof(local_round_trip)) == 0);
        assert(thumb1_codegen_return_local_word_arg(local_code, 11) == 0);
        assert(local_code[0] == 0x00 && local_code[1] == 0xb5);
    }

    /* Two independent stack locals are spilled, reloaded and added. */
    {
        const uint8_t expected[] = {
            0x00, 0xb5, /* push {lr} */
            0x83, 0xb0, /* sub sp, #12 (8 local bytes + alignment pad) */
            0x00, 0x90, /* str r0, [sp, #0] */
            0x01, 0x91, /* str r1, [sp, #4] */
            0x00, 0x98, /* ldr r0, [sp, #0] */
            0x01, 0x99, /* ldr r1, [sp, #4] */
            0x08, 0x18, /* adds r0, r1 */
            0x03, 0xb0, /* add sp, #12 */
            0x00, 0xbd  /* pop {pc} */
        };
        uint8_t local_code[24];
        memset(local_code, 0xcc, sizeof(local_code));
        assert(thumb1_codegen_return_local_sum_args(local_code,
                                                     sizeof(local_code)) == sizeof(expected));
        assert(memcmp(local_code, expected, sizeof(expected)) == 0);
        assert(thumb1_codegen_return_local_sum_args(local_code, 23) == 0);
    }


    /* Integer ALU operations and variable shifts work after stack spilling. */
    {
        uint8_t local_code[24], direct[4];
        unsigned operation;
        for (operation = 0; operation < 11; ++operation) {
            size_t direct_length = operation <= 6
                ? thumb1_codegen_return_binary_args(direct, sizeof(direct), operation)
                : thumb1_codegen_return_shift_args(direct, sizeof(direct), operation - 7);
            assert(direct_length == 4);
            memset(local_code, 0xcc, sizeof(local_code));
            assert(thumb1_codegen_return_local_binary_args(local_code,
                       sizeof(local_code), operation) == 18);
            assert(local_code[12] == direct[0] && local_code[13] == direct[1]);
            assert(local_code[14] == 0x03 && local_code[15] == 0xb0);
            assert(local_code[16] == 0x00 && local_code[17] == 0xbd);
        }
        /* The complete sequence is 18 bytes; do not require the old
           oversized 24-byte scratch-buffer capacity. */
        assert(thumb1_codegen_return_local_binary_args(local_code, 18, 0) == 18);
        assert(thumb1_codegen_return_local_binary_args(local_code, 17, 0) == 0);
        assert(thumb1_codegen_return_local_binary_args(local_code, 24, 11) == 0);
    }


    /* Unary NEG/MVN lowering also composes with a stack-local spill. */
    {
        uint8_t local_code[16], direct[4];
        unsigned operation;
        for (operation = 0; operation < 2; ++operation) {
            assert(thumb1_codegen_return_unary(direct, sizeof(direct),
                                                operation) == 4);
            memset(local_code, 0xcc, sizeof(local_code));
            assert(thumb1_codegen_return_local_unary_arg(local_code,
                       sizeof(local_code), operation) == 14);
            assert(local_code[8] == direct[0] && local_code[9] == direct[1]);
            assert(local_code[10] == 0x01 && local_code[11] == 0xb0);
            assert(local_code[12] == 0x00 && local_code[13] == 0xbd);
        }
        assert(thumb1_codegen_return_local_unary_arg(local_code, 16, 2) == 0);
        assert(thumb1_codegen_return_local_unary_arg(local_code, 13, 0) == 0);
    }

    return 0;
}
