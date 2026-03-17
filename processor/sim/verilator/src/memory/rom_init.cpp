#include "rom.h"

uint8_t rom[ROM_SIZE];
size_t rom_img_size = 0;

void init_rom(char *img_file) {
  if (img_file == NULL) {
    Log("No image is given. Use the default build-in image.");
    const uint32_t default_img[] = {
        0x10000537, // lui a0, 0x10000 (a0 = 0x10000000)
        0x04800593, // li a1, 72  ('H')
        0x00b50023, // sb a1, 0(a0)
        0x06500593, // li a1, 101 ('e')
        0x00b50023, // sb a1, 0(a0)
        0x06c00593, // li a1, 108 ('l')
        0x00b50023, // sb a1, 0(a0)
        0x06c00593, // li a1, 108 ('l')
        0x00b50023, // sb a1, 0(a0)
        0x06f00593, // li a1, 111 ('o')
        0x00b50023, // sb a1, 0(a0)
        0x00a00593, // li a1, 10  ('\n')
        0x00b50023, // sb a1, 0(a0)
        0x0000006f  // jal zero, 0
    };
    memcpy(rom, default_img, sizeof(default_img));
    rom_img_size = sizeof(default_img);
    return;
  }

  FILE *fp = fopen(img_file, "rb");
  assert(fp);

  fseek(fp, 0, SEEK_END);
  long size = ftell(fp);

  printf("The image is %s, size = %ld\n", img_file, size);

  fseek(fp, 0, SEEK_SET);
  if (size > ROM_SIZE) {
    printf("Image size too large!\n");
    assert(0);
  }

  rom_img_size = size;

  int ret = fread(rom, size, 1, fp);
  assert(ret == 1);

  fclose(fp);
}
