#include <assert.h>
#include <stdint.h>
#include "mips-reloc.h"

int main(void)
{
    uint32_t word;

    word = 0;
    assert(tcc_mips_reloc_apply(TCC_MIPS_R_32, &word, 0x08801234u, 0));
    assert(word == 0x08801234u);

    /* JAL opcode survives while the 26-bit target is relocated. */
    word = 0x0c000000u;
    assert(tcc_mips_reloc_apply(TCC_MIPS_R_26, &word,
                               0x08801000u, 0x08800000u));
    assert(word == 0x0e200400u);
    word = 0x0c000000u;
    assert(!tcc_mips_reloc_apply(TCC_MIPS_R_26, &word,
                                 0x18801000u, 0x08800000u));
    assert(word == 0x0c000000u);

    /* HI16 carry adjustment pairs with a sign-extended LO16. */
    word = 0x3c080000u;
    assert(tcc_mips_reloc_apply(TCC_MIPS_R_HI16, &word,
                                0x12348000u, 0));
    assert(word == 0x3c081235u);
    word = 0x25080000u;
    assert(tcc_mips_reloc_apply(TCC_MIPS_R_LO16, &word,
                                0x12348000u, 0));
    assert(word == 0x25088000u);

    /* PC16 displacement is relative to the instruction after the branch. */
    word = 0x10000000u;
    assert(tcc_mips_reloc_apply(TCC_MIPS_R_PC16, &word,
                                0x08800014u, 0x08800000u));
    assert(word == 0x10000004u);
    word = 0x10000000u;
    assert(!tcc_mips_reloc_apply(TCC_MIPS_R_PC16, &word,
                                 0x08800003u, 0x08800000u));
    assert(word == 0x10000000u);
    assert(!tcc_mips_reloc_apply(TCC_MIPS_R_PC16, &word,
                                 0x09020000u, 0x08800000u));
    assert(word == 0x10000000u);

    assert(!tcc_mips_reloc_apply(255, &word, 0, 0));
    assert(!tcc_mips_reloc_apply(TCC_MIPS_R_32, 0, 0, 0));
    return 0;
}
