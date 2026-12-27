#include <assert.h>
#include <stdint.h>
#include <stdlib.h>
#include <stdio.h>
#include <string.h>
#include "mips-psp-elf.h"

int main(int argc, char **argv)
{
    static const uint8_t code[8] = {0x00,0x00,0x00,0x00,0x03,0xe0,0x00,0x08};
    TCCMipsPspElf32Config cfg = {0x08800000u, 4u, 0u};
    uint8_t *image;
    size_t size = 0;
    assert(tcc_mips_psp_elf32_write(code, sizeof(code), &cfg, NULL, 0,
                                   &size) == TCC_MIPS_PSP_ELF_BUFFER_TOO_SMALL);
    assert(size == 0x1008u);
    image = (uint8_t *)malloc(size);
    assert(image != NULL);
    assert(tcc_mips_psp_elf32_write(code, sizeof(code), &cfg, image, size,
                                   &size) == TCC_MIPS_PSP_ELF_OK);
    assert(memcmp(image, "\177ELF", 4) == 0);
    assert(image[4] == 1 && image[5] == 1);
    assert(image[16] == 2 && image[18] == 8);
    assert(image[28] == 52 && image[44] == 1);
    assert(image[52] == 1 && image[56] == 0 && image[57] == 0x10);
    assert(image[60] == 0 && image[61] == 0 && image[62] == 0x80 && image[63] == 0x08);
    assert(image[68] == 8 && image[72] == 8);
    assert(image[76] == 5 && image[80] == 0 && image[81] == 0x10);
    assert(memcmp(image + 0x1000, code, sizeof(code)) == 0);
    if (argc > 1) {
        FILE *fp = fopen(argv[1], "wb");
        assert(fp != NULL);
        assert(fwrite(image, 1, size, fp) == size);
        assert(fclose(fp) == 0);
    }
    cfg.load_address = 0x08800004u;
    assert(tcc_mips_psp_elf32_write(code, sizeof(code), &cfg, image, size,
                                   &size) == TCC_MIPS_PSP_ELF_INVALID);
    cfg.load_address = 0x08800000u;
    cfg.entry_offset = 8;
    assert(tcc_mips_psp_elf32_write(code, sizeof(code), &cfg, image, size,
                                   &size) == TCC_MIPS_PSP_ELF_INVALID);
    free(image);
    return 0;
}
