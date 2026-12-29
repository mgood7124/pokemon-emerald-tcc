#include <assert.h>
#include <stdint.h>
#include "../vendor/tcc/libtcc/src/arm-thumb-reloc.h"

int main(void)
{
    {
        uint8_t veneer[12];
        size_t entry = 99, n;
        n = arm_thumb_emit_interworking_veneer(veneer, sizeof(veneer), 0, &entry);
        assert(n == 8 && entry == 0);
        assert(veneer[0] == 0x78 && veneer[1] == 0x47);
        assert(veneer[2] == 0xc0 && veneer[3] == 0x46);
        assert(veneer[4] == 0xfe && veneer[5] == 0xff &&
               veneer[6] == 0xff && veneer[7] == 0xea);
        n = arm_thumb_emit_interworking_veneer(veneer, sizeof(veneer), 2, &entry);
        assert(n == 10 && entry == 2);
        assert(veneer[0] == 0xc0 && veneer[1] == 0x46);
        assert(veneer[2] == 0x78 && veneer[3] == 0x47);
        {
            uint32_t branch = 0;
            assert(arm_thumb_interworking_branch24(8, &branch));
            assert(branch == 0xea000000u);
            assert(arm_thumb_interworking_branch24(12, &branch));
            assert(branch == 0xea000001u);
            assert(arm_thumb_interworking_branch24(-33554424, &branch));
            assert(branch == 0xea800000u);
            assert(!arm_thumb_interworking_branch24(10, &branch));
            assert(arm_thumb_interworking_branch24(33554436, &branch));
            assert(branch == 0xea7fffffu);
            assert(!arm_thumb_interworking_branch24(-33554428, &branch));
            assert(!arm_thumb_interworking_branch24(8, 0));
            assert(!arm_thumb_interworking_branch24(INT64_MIN, &branch));
            assert(!arm_thumb_interworking_branch24(INT64_MAX, &branch));
            /* Boundary values around ARM PC+8 subtraction and branch range. */
            assert(!arm_thumb_interworking_branch24(INT64_MIN + 7, &branch));
            assert(!arm_thumb_interworking_branch24(INT64_MAX - 3, &branch));
            {
                size_t untouched_entry = 77;
                assert(!arm_thumb_emit_interworking_veneer_to(veneer, sizeof(veneer),
                       0, INT64_MAX, 0, &untouched_entry));
                assert(untouched_entry == 77);
                assert(!arm_thumb_emit_interworking_veneer_to(veneer, sizeof(veneer),
                       0, 0, INT64_MIN, &untouched_entry));
                assert(untouched_entry == 77);
                assert(!arm_thumb_emit_interworking_veneer_to(veneer, sizeof(veneer),
                       0, INT64_MIN, INT64_MAX, &untouched_entry));
                assert(untouched_entry == 77);
            }
            {
                size_t veneer_entry = 99;
                assert(arm_thumb_emit_interworking_veneer_to(veneer, sizeof(veneer),
                       0, 0x1000, 0x100c, &veneer_entry) == 8);
                assert(veneer_entry == 0);
                assert(veneer[4] == 0x00 && veneer[5] == 0x00 &&
                       veneer[6] == 0x00 && veneer[7] == 0xea);
                assert(arm_thumb_emit_interworking_veneer_to(veneer, sizeof(veneer),
                       2, 0x1002, 0x1010, &veneer_entry) == 10);
                assert(veneer_entry == 2);
                assert(veneer[6] == 0x00 && veneer[7] == 0x00 &&
                       veneer[8] == 0x00 && veneer[9] == 0xea);
                assert(!arm_thumb_emit_interworking_veneer_to(veneer, sizeof(veneer),
                       0, 0x1000, 0x100a, &veneer_entry));
            }
        }
        assert(arm_thumb_interworking_veneer_size(1) == 0);
        assert(!arm_thumb_emit_interworking_veneer(veneer, 7, 0, &entry));
        assert(!arm_thumb_emit_interworking_veneer(veneer, sizeof(veneer), 1, &entry));
        assert(!arm_thumb_emit_interworking_veneer(veneer, sizeof(veneer), 0, 0));
    }
    uint16_t result = 0;
    assert(arm_thumb_reloc_pc11(0xe000, 4, &result) && result == 0xe000);
    assert(arm_thumb_reloc_pc11(0xe000, 2050, &result) && result == 0xe3ff);
    assert(arm_thumb_reloc_pc11(0xe000, -2044, &result) && result == 0xe400);
    assert(!arm_thumb_reloc_pc11(0xe000, 2052, &result));
    assert(!arm_thumb_reloc_pc11(0xe000, -2046, &result));
    assert(!arm_thumb_reloc_pc11(0xd000, 4, &result));
    assert(!arm_thumb_reloc_pc11(0xe000, 5, &result));
    assert(arm_thumb_reloc_pc9(0xd100, 4, &result) && result == 0xd100);
    assert(arm_thumb_reloc_pc9(0xd000, 258, &result) && result == 0xd07f);
    assert(arm_thumb_reloc_pc9(0xd000, -252, &result) && result == 0xd080);
    assert(!arm_thumb_reloc_pc9(0xd000, 260, &result));
    assert(!arm_thumb_reloc_pc9(0xd000, -254, &result));
    assert(!arm_thumb_reloc_pc9(0xde00, 4, &result));
    assert(!arm_thumb_reloc_pc9(0xe000, 4, &result));
    assert(!arm_thumb_reloc_pc9(0xd000, 5, &result));
    /* Exercise ELF S + A - P arithmetic, including Thumb PC+4. */
    assert(arm_thumb_reloc_pc11_to(0xe000, 0x1004, 0x1000, &result));
    assert(result == 0xe000);
    assert(arm_thumb_reloc_pc11_to(0xe001, 0x1008, 0x1000, &result));
    assert(result == 0xe003);
    assert(arm_thumb_reloc_pc11_to(0xe7ff, 0x0ffc, 0x1000, &result));
    assert(result == 0xe7fb);
    assert(!arm_thumb_reloc_pc11_to(0xe000, 0x1005, 0x1000, &result));
    /* Reject overflowing ELF address arithmetic and PC-bias underflow. */
    assert(!arm_thumb_reloc_pc11_to(0xe000, INT64_MAX, -1, &result));
    assert(!arm_thumb_reloc_pc11_to(0xe000, INT64_MIN, 1, &result));
    assert(!arm_thumb_reloc_pc11(0xe000, INT64_MIN, &result));
    assert(arm_thumb_reloc_pc9_to(0xd000, 0x1004, 0x1000, &result));
    assert(result == 0xd000);
    assert(arm_thumb_reloc_pc9_to(0xd001, 0x1008, 0x1000, &result));
    assert(result == 0xd003);
    assert(arm_thumb_reloc_pc9_to(0xd0ff, 0x0ffc, 0x1000, &result));
    assert(result == 0xd0fb);
    assert(!arm_thumb_reloc_pc9_to(0xde00, 0x1004, 0x1000, &result));
    assert(!arm_thumb_reloc_pc9_to(0xd000, 0x1005, 0x1000, &result));
    assert(!arm_thumb_reloc_pc9_to(0xd000, INT64_MAX, -1, &result));
    assert(!arm_thumb_reloc_pc9(0xd000, INT64_MIN, &result));

    {
        uint16_t hi = 0xf000, lo = 0xf800, patched_hi = 0, patched_lo = 0;
        assert(arm_thumb_reloc_bl22(hi, lo, 4, &patched_hi, &patched_lo));
        assert(patched_hi == 0xf000 && patched_lo == 0xf800);
        assert(arm_thumb_reloc_bl22(hi, lo, 4194306, &patched_hi, &patched_lo));
        assert(patched_hi == 0xf3ff && patched_lo == 0xffff);
        assert(arm_thumb_reloc_bl22(hi, lo, -4194300, &patched_hi, &patched_lo));
        assert(patched_hi == 0xf400 && patched_lo == 0xf800);
        assert(!arm_thumb_reloc_bl22(hi, lo, 4194308, &patched_hi, &patched_lo));
        assert(!arm_thumb_reloc_bl22(hi, lo, -4194302, &patched_hi, &patched_lo));
        assert(!arm_thumb_reloc_bl22(0xe000, lo, 4, &patched_hi, &patched_lo));
        assert(!arm_thumb_reloc_bl22(hi, 0xe800, 4, &patched_hi, &patched_lo));
        {
            int64_t addend = 123;
            assert(arm_thumb_reloc_bl22_addend(hi, lo, &addend) && addend == 0);
            assert(arm_thumb_reloc_bl22_addend(0xf000, 0xffff, &addend));
            assert(addend == 4094);
            assert(arm_thumb_reloc_bl22_addend(0xf7ff, 0xf800, &addend));
            assert(addend == -4096);
            assert(arm_thumb_reloc_bl22_addend(0xf400, 0xf800, &addend));
            assert(addend == -4194304);
            assert(!arm_thumb_reloc_bl22_addend(0xe000, 0xf800, &addend));
            assert(!arm_thumb_reloc_bl22_addend(0xf000, 0xe800, &addend));
            assert(!arm_thumb_reloc_bl22_addend(0xf000, 0xf800, 0));
        }
        assert(!arm_thumb_reloc_bl22(hi, lo, 5, &patched_hi, &patched_lo));
        /* End-to-end relocation arithmetic: S + A - P with the implicit
           BL addend, including the architectural Thumb PC bias. */
        assert(arm_thumb_reloc_bl22_to(hi, lo, 0x1004, 0x1000,
                                       &patched_hi, &patched_lo));
        assert(patched_hi == 0xf000 && patched_lo == 0xf800);
        assert(arm_thumb_reloc_bl22_to(hi, lo, 0x1008, 0x1000,
                                       &patched_hi, &patched_lo));
        assert(patched_hi == 0xf000 && patched_lo == 0xf802);
        assert(arm_thumb_reloc_bl22_to(hi, lo, 0x0ffc, 0x1000,
                                       &patched_hi, &patched_lo));
        assert(patched_hi == 0xf7ff && patched_lo == 0xfffc);
        patched_hi = 0x1234; patched_lo = 0x5678;
        assert(!arm_thumb_reloc_bl22_to(hi, lo, 0x1005, 0x1000,
                                        &patched_hi, &patched_lo));
        assert(patched_hi == 0x1234 && patched_lo == 0x5678);
        assert(!arm_thumb_reloc_bl22_to(hi, lo, INT64_MAX, -1,
                                        &patched_hi, &patched_lo));
        assert(patched_hi == 0x1234 && patched_lo == 0x5678);
        assert(!arm_thumb_reloc_bl22(hi, lo, INT64_MIN,
                                     &patched_hi, &patched_lo));
    }

    /* PLT membership uses a half-open range and must not overflow when
       the section base is near the top of the address space. */
    {
        assert(arm_thumb_address_in_range(0x1000, 0x1000, 1));
        assert(arm_thumb_address_in_range(0x10ff, 0x1000, 0x100));
        assert(!arm_thumb_address_in_range(0x1100, 0x1000, 0x100));
        assert(!arm_thumb_address_in_range(0x0fff, 0x1000, 0x100));
        assert(!arm_thumb_address_in_range(0x1000, 0x1000, 0));
        assert(arm_thumb_address_in_range(UINT64_MAX - 1,
                                          UINT64_MAX - 3, 3));
        assert(!arm_thumb_address_in_range(UINT64_MAX,
                                           UINT64_MAX - 3, 3));
        assert(arm_thumb_address_in_range(UINT64_MAX,
                                          UINT64_MAX, UINT64_MAX));
    }
    /* A Thumb symbol's low bit is an ISA-state tag, not an address bit. */
    {
        assert(arm_thumb_code_address_in_range(0x1001, 0x1000, 2));
        assert(arm_thumb_code_address_in_range(0x1003, 0x1000, 4));
        assert(!arm_thumb_code_address_in_range(0x1005, 0x1000, 4));
        assert(!arm_thumb_code_address_in_range(0x0fff, 0x1000, 4));
        assert(arm_thumb_code_address_in_range(UINT64_MAX,
                                              UINT64_MAX - 1, 2));
    }
    /* Caller-section selection must reject addresses outside a section,
       truncated instructions, and arithmetic at the upper boundary. */
    {
        int64_t veneer_address = -1;
        assert(arm_thumb_veneer_address(0x1000, 0x20, 0, &veneer_address));
        assert(veneer_address == 0x1020);
        assert(arm_thumb_veneer_address(0x1000, 0x20, 2, &veneer_address));
        assert(veneer_address == 0x1022);
        assert(!arm_thumb_veneer_address(UINT64_MAX, 0, 0, &veneer_address));
        assert(!arm_thumb_veneer_address((uint64_t)INT64_MAX, 1, 0, &veneer_address));
        assert(!arm_thumb_veneer_address(0x1000, SIZE_MAX, 8, &veneer_address));
        veneer_address = 0x1234;
        assert(!arm_thumb_veneer_address(0x1000, 0, 0, 0));
        assert(veneer_address == 0x1234);
        assert(arm_thumb_veneer_section_contains(0x1000, 0x100, 0x1000, 4));
        assert(arm_thumb_veneer_section_contains(0x1000, 0x100, 0x10fc, 4));
        assert(!arm_thumb_veneer_section_contains(0x1000, 0x100, 0x10fd, 4));
        assert(!arm_thumb_veneer_section_contains(0x1000, 0x100, 0x1100, 4));
        assert(!arm_thumb_veneer_section_contains(0x1000, 0x100, 0x0fff, 4));
        assert(!arm_thumb_veneer_section_contains(UINT64_MAX - 3, 16,
                                                   UINT64_MAX - 1, 4));
        assert(arm_thumb_veneer_section_contains(0, SIZE_MAX, 0, 0));
        assert(arm_thumb_veneer_section_contains(0x2000, 4, 0x2004, 0));
        assert(!arm_thumb_veneer_section_contains(0x2000, 4, 0x2004, 1));
    }
    /* The ELF-facing BL wrapper rejects address-width overflow and
       strips the state bit without changing the relocation's byte address. */
    {
        uint16_t first = 0xf000, second = 0xf800;
        uint16_t patched_first = 0, patched_second = 0;
        assert(arm_thumb_reloc_bl22_addr(first, second, 0x1005, 0x1000,
                                         &patched_first, &patched_second));
        assert(patched_first == first && patched_second == second);
        assert(!arm_thumb_reloc_bl22_addr(first, second, UINT64_MAX, 0x1000,
                                          &patched_first, &patched_second));
        assert(!arm_thumb_reloc_bl22_addr(first, second, 0x1000, UINT64_MAX,
                                          &patched_first, &patched_second));
        assert(!arm_thumb_reloc_bl22_addr(first, second,
                    (uint64_t)INT64_MAX + 1, 0x1000,
                    &patched_first, &patched_second));
    }
    /* ELF address wrappers reject values that cannot be represented by
       the signed checked-arithmetic helpers, without implementation-defined
       unsigned-to-signed conversions. */
    {
        uint16_t untouched = 0x5a5a;
        assert(arm_thumb_reloc_pc11_addr(0xe000, 0x1005, 0x1000, &result));
        assert(result == 0xe000);
        assert(arm_thumb_reloc_pc9_addr(0xd000, 0x1005, 0x1000, &result));
        assert(result == 0xd000);
        assert(!arm_thumb_reloc_pc11_addr(0xe000, UINT64_MAX, 0x1000, &untouched));
        assert(untouched == 0x5a5a);
        assert(!arm_thumb_reloc_pc9_addr(0xd000, 0x1000, UINT64_MAX, &untouched));
        assert(untouched == 0x5a5a);
        assert(!arm_thumb_reloc_pc11_addr(0xe000, 0x1000,
                                          (uint64_t)INT64_MAX + 1, &untouched));
        assert(!arm_thumb_reloc_pc9_addr(0xd000,
                                         (uint64_t)INT64_MAX + 1,
                                         0x1000, &untouched));
        assert(untouched == 0x5a5a);
    }
    /* Exhaustively exercise every signed immediate in both ARMv4T
       16-bit branch relocation formats. */
    {
        unsigned imm;
        for (imm = 0; imm < 0x800; ++imm) {
            uint16_t instruction = (uint16_t)(0xe000u | imm);
            uint16_t patched = 0;
            int displacement = ((imm & 0x400u) ?
                                (int)imm - 0x800 : (int)imm) * 2;
            int biased = displacement - 4;
            assert(arm_thumb_reloc_pc11_to(instruction, 0, 0, &patched) ==
                   (biased >= -2048 && biased <= 2046));
            if (biased >= -2048 && biased <= 2046)
                assert((patched & 0x07ffu) ==
                       ((unsigned)(biased >> 1) & 0x07ffu));
        }
        for (imm = 0; imm < 0x100; ++imm) {
            unsigned cond;
            for (cond = 0; cond < 14; ++cond) {
                uint16_t instruction = (uint16_t)(0xd000u | (cond << 8) | imm);
                uint16_t patched = 0;
                int displacement = ((imm & 0x80u) ?
                                    (int)imm - 0x100 : (int)imm) * 2;
                int biased = displacement - 4;
                assert(arm_thumb_reloc_pc9_to(instruction, 0, 0, &patched) ==
                       (biased >= -256 && biased <= 254));
                if (biased >= -256 && biased <= 254) {
                    assert((patched & 0x00ffu) ==
                           ((unsigned)(biased >> 1) & 0x00ffu));
                    assert((patched & 0xff00u) == (instruction & 0xff00u));
                }
            }
        }
    }
    /* Failed relocations must leave caller-owned output untouched. */
    {
        uint16_t untouched = 0x5a5a;
        assert(!arm_thumb_reloc_pc11_to(0xd000, 0x1004, 0x1000, &untouched));
        assert(untouched == 0x5a5a);
        assert(!arm_thumb_reloc_pc9_to(0xe000, 0x1004, 0x1000, &untouched));
        assert(untouched == 0x5a5a);
        assert(!arm_thumb_reloc_pc9_to(0xde00, 0x1004, 0x1000, &untouched));
        assert(untouched == 0x5a5a);
    }
    /* Exhaust every signed 22-bit ARMv4T BL implicit addend. A target at
       P+4 cancels the architectural PC bias, so linking must preserve both
       immediate fields exactly for all 4,194,304 encodings. */
    {
        unsigned addend_bits;
        for (addend_bits = 0; addend_bits < 0x400000u; ++addend_bits) {
            uint16_t first = (uint16_t)(0xf000u | (addend_bits >> 11));
            uint16_t second = (uint16_t)(0xf800u | (addend_bits & 0x7ffu));
            uint16_t linked_first = 0, linked_second = 0;
            int64_t decoded = 0;
            assert(arm_thumb_reloc_bl22_addend(first, second, &decoded));
            assert(decoded == ((addend_bits & 0x200000u) ?
                   (int64_t)addend_bits - 0x400000ll :
                   (int64_t)addend_bits) * 2);
            assert(arm_thumb_reloc_bl22_to(first, second, 0x1004, 0x1000,
                                           &linked_first, &linked_second));
            assert(linked_first == first);
            assert(linked_second == second);
        }
    }
    return 0;
}
