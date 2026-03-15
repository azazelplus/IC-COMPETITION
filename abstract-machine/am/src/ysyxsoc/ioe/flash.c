#include "../npc.h"
#include <am.h>
#include <assert.h>
#include <stdint.h>

#define CTRL 0b0010000101000000
#define SS 0b00000001

#define DIVIDER_OFFSET 0x14
#define SS_OFFSET 0x18
#define CTRL_OFFSET 0x10

void __am_flash_config(AM_FLASH_CONFIG_T *cfg) {
  // configure SPI for flash
  outw(SPI_ADDR + DIVIDER_OFFSET, cfg->divider);
  outb(SPI_ADDR + SS_OFFSET, SS);
};

void __am_flash_res(AM_FLASH_RES_T *rx) {
  // read
  while ((inw(SPI_ADDR + CTRL_OFFSET) & 0x0100) != 0)
    ;
  uint32_t data = inl(SPI_ADDR + 0x00);
  rx->data = ((data & 0xFF) << 24) | ((data & 0xFF00) << 8) |
             ((data & 0xFF0000) >> 8) | ((data & 0xFF000000) >> 24);
}

void __am_flash_req(AM_FLASH_REQ_T *tx) {
  uint32_t inst = (tx->addr & 0xFFFFFF) | (0x03 << 24);
  // write command
  outl(SPI_ADDR + 0x00, inst);
  outl(SPI_ADDR + 0x04, inst);
  outw(SPI_ADDR + CTRL_OFFSET, CTRL);
};
