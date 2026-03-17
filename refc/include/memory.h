#ifndef __REFC_MEMORY_H__
#define __REFC_MEMORY_H__

#include "common.h"

#define ROM_BASE 0x30000000u
#define ROM_SIZE 0x10000000u
#define RAM_BASE 0xa0000000u
#define RAM_SIZE 0x20000000u

#define SERIAL_PORT 0x10000000u
#define SERIAL_IIR  (SERIAL_PORT + 0x2u)
#define RTC_ADDR    0x02000000u

void init_mem(void);
void reset_mem(void);
void load_image(const char *img_file);

uint8_t *guest_to_host(paddr_t addr);
word_t paddr_read(paddr_t addr, int len);
void paddr_write(paddr_t addr, int len, word_t data);
word_t vaddr_ifetch(vaddr_t addr, int len);
word_t vaddr_read(vaddr_t addr, int len);
void vaddr_write(vaddr_t addr, int len, word_t data);

#endif
