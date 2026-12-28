/* MIPS ELF32 relocation primitives for little-endian Allegrex objects.
 * Isolated linker foundation; not yet wired into libtcc's ELF writer.
 */
#ifndef TCC_MIPS_RELOC_H
#define TCC_MIPS_RELOC_H
#include <stdint.h>

/* ELF MIPS relocation numbers used by the initial PSP linker subset. */
enum {
    TCC_MIPS_R_32 = 2,
    TCC_MIPS_R_26 = 4,
    TCC_MIPS_R_HI16 = 5,
    TCC_MIPS_R_LO16 = 6,
    TCC_MIPS_R_PC16 = 10
};

/* Apply one relocation to an instruction/data word.
 * value is S+A for absolute relocations; for PC16 it is S+A and place is P.
 * HI16 receives the full S+A value so it can apply the MIPS carry adjustment.
 * On failure, *word is left unchanged.
 */
int tcc_mips_reloc_apply(unsigned type, uint32_t *word,
                         uint32_t value, uint32_t place);
#endif
