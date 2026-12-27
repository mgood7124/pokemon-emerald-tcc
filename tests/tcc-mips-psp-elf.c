#include <assert.h>
#include <stdint.h>
#include <stdlib.h>
#include <stdio.h>
#include <string.h>
#include "mips-psp-elf.h"

int main(int argc, char **argv)
{
    static const uint8_t code[8] = {0,0,0,0,3,0xe0,0,8};
    static const uint8_t data[4] = {1,2,3,4};
    TCCMipsPspElf32Config cfg = {0x08800000u,4u,0u};
    TCCMipsPspElf32ImageConfig image_cfg = {0x08800000u,4u,0u};
    uint8_t *image;
    size_t size=0;
    assert(tcc_mips_psp_elf32_write(code,sizeof(code),&cfg,NULL,0,&size)==TCC_MIPS_PSP_ELF_BUFFER_TOO_SMALL);
    assert(size==0x1008u);
    image=(uint8_t*)malloc(0x3004u); assert(image);
    assert(tcc_mips_psp_elf32_write(code,sizeof(code),&cfg,image,0x3004u,&size)==TCC_MIPS_PSP_ELF_OK);
    assert(image[16]==2 && image[18]==8 && image[44]==1);
    assert(memcmp(image+0x1000,code,sizeof(code))==0);
    assert(tcc_mips_psp_elf32_write_image(code,sizeof(code),data,sizeof(data),16,&image_cfg,NULL,0,&size)==TCC_MIPS_PSP_ELF_BUFFER_TOO_SMALL);
    assert(size==0x2004u);
    assert(tcc_mips_psp_elf32_write_image(code,sizeof(code),data,sizeof(data),16,&image_cfg,image,0x3004u,&size)==TCC_MIPS_PSP_ELF_OK);
    assert(image[44]==2);
    assert(image[52]==1 && image[84]==1);
    assert(image[56]==0 && image[57]==0x10);
    assert(image[88]==0 && image[89]==0x20);
    assert(image[100]==4 && image[104]==20);
    assert(image[108]==6 && image[112]==0 && image[113]==0x10);
    assert(memcmp(image+0x1000,code,sizeof(code))==0);
    assert(memcmp(image+0x2000,data,sizeof(data))==0);
    if(argc>1){FILE *fp=fopen(argv[1],"wb");assert(fp);assert(fwrite(image,1,size,fp)==size);assert(fclose(fp)==0);}
    /* A pure BSS segment has no file payload but retains its memory size. */
    image_cfg.load_address=0x08800000u;
    assert(tcc_mips_psp_elf32_write_image(code,sizeof(code),NULL,0,16,&image_cfg,image,0x3004u,&size)==TCC_MIPS_PSP_ELF_OK);
    assert(size==0x2000u);
    assert(image[100]==0 && image[104]==16);

    image_cfg.load_address=0x08800004u;
    assert(tcc_mips_psp_elf32_write_image(code,sizeof(code),data,sizeof(data),16,&image_cfg,image,0x3004u,&size)==TCC_MIPS_PSP_ELF_INVALID);

    /* The data virtual address must not wrap at the ELF32 address boundary. */
    image_cfg.load_address=0xfffff000u;
    assert(tcc_mips_psp_elf32_write_image(code,sizeof(code),data,sizeof(data),16,&image_cfg,image,0x3004u,&size)==TCC_MIPS_PSP_ELF_OVERFLOW);
    free(image);
    return 0;
}
