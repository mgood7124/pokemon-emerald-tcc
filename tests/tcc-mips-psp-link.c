#include <assert.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include "mips-psp-link.h"
#include "mips-reloc.h"

int main(int argc, char **argv)
{
    static const uint8_t text[] = {
        0x00, 0x00, 0x00, 0x08, /* j callee */
        0x00, 0x00, 0x00, 0x00, /* delay slot */
        0x08, 0x00, 0xe0, 0x03, /* jr $ra */
        0x00, 0x00, 0x00, 0x00
    };
    static const TCCMipsElf32Symbol symbols[] = {
        {"callee", 8, 8, 0x12, 0, TCC_MIPS_ELF32_SHN_TEXT}
    };
    static const TCCMipsElf32Relocation relocations[] = {
        {0, 0, TCC_MIPS_R_26}
    };
    const TCCMipsPspLinkConfig config = {0x08800000u, 0, NULL, NULL};
    uint8_t *image;
    size_t size = 0;
    FILE *file;
    assert(argc == 2);
    assert(tcc_mips_psp_link_text(text, sizeof(text), symbols, 1,
        relocations, 1, &config, NULL, 0, &size) ==
        TCC_MIPS_ELF32_BUFFER_TOO_SMALL);
    assert(size > 52);
    image = (uint8_t *)malloc(size);
    assert(image != NULL);
    assert(tcc_mips_psp_link_text(text, sizeof(text), symbols, 1,
        relocations, 1, &config, image, size, &size) == TCC_MIPS_ELF32_OK);
    file = fopen(argv[1], "wb");
    assert(file != NULL);
    assert(fwrite(image, 1, size, file) == size);
    assert(fclose(file) == 0);
    free(image);
    return 0;
}
