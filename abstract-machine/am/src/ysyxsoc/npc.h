#ifndef NPC_H__
#define NPC_H__

#include <klib-macros.h>

#include "riscv.h" 

#define SERIAL_PORT (0x10000000)
#define SERIAL_LCR_OFFSET (0x00000003)
#define SERIAL_LSB_OFFSET (0x00000000)
#define SERIAL_MSB_OFFSET (0x00000001)
#define SERIAL_IER_OFFSET (0x00000001)
#define SERIAL_IIR_OFFSET (0x00000002)
#define RTC_ADDR (0x02000000)
#define SPI_ADDR (0x10001000)
#define FLASH_ADDR (0x30000000)
#define KEY_ADDR (0x10011000)
#define FB_ADDR (0x21000000)

#endif
