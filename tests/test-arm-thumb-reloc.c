#include <assert.h>
#include <stdint.h>
#include "../vendor/tcc/libtcc/src/arm-thumb-reloc.h"

int main(void)
{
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
            assert(addend == -4194304);
            assert(arm_thumb_reloc_bl22_addend(0xf400, 0xf800, &addend));
            assert(addend == -4194304);
            assert(!arm_thumb_reloc_bl22_addend(0xe000, 0xf800, &addend));
            assert(!arm_thumb_reloc_bl22_addend(0xf000, 0xe800, &addend));
            assert(!arm_thumb_reloc_bl22_addend(0xf000, 0xf800, 0));
        }
        assert(!arm_thumb_reloc_bl22(hi, lo, 5, &patched_hi, &patched_lo));
    }
    return 0;
}
