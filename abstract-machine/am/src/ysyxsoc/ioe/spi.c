#include "../npc.h"
#include <am.h>

#define DIVIDER_OFFSET 0x14
#define SS_OFFSET 0x18
#define CTRL_OFFSET 0x10

void __am_spi_config(AM_SPI_CONFIG_T *cfg) {
  outw(SPI_ADDR + DIVIDER_OFFSET, cfg->divider);
  outb(SPI_ADDR + SS_OFFSET, cfg->ss);
}

void __am_spi_tx(AM_SPI_TX_T *tx) {
  outl(SPI_ADDR + 0x00, tx->data0);
  outl(SPI_ADDR + 0x04, tx->data1);
  outl(SPI_ADDR + 0x08, tx->data2);
  outl(SPI_ADDR + 0x0c, tx->data3);
  outw(SPI_ADDR + CTRL_OFFSET, tx->ctrl);
}

void __am_spi_rx(AM_SPI_RX_T *rx) {
  while ((inw(SPI_ADDR + CTRL_OFFSET) & 0x0100) != 0)
    ;
  rx->data0 = inl(SPI_ADDR + 0x00);
  rx->data1 = inl(SPI_ADDR + 0x04);
  rx->data2 = inl(SPI_ADDR + 0x08);
  rx->data3 = inl(SPI_ADDR + 0x0c);
}