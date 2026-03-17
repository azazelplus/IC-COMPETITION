#include "memory.h"
#include "cpu.h"

#include <sys/time.h>

static uint8_t *rom = NULL;
static uint8_t *ram = NULL;
static uint64_t boot_time_us = 0;

static uint64_t now_us(void) {
  struct timeval tv;
  gettimeofday(&tv, NULL);
  return (uint64_t)tv.tv_sec * 1000000ull + (uint64_t)tv.tv_usec;
}

void init_mem(void) {
  if (rom == NULL) {
    rom = (uint8_t *)malloc(ROM_SIZE);
    Assert(rom, "malloc rom failed");
  }
  if (ram == NULL) {
    ram = (uint8_t *)malloc(RAM_SIZE);
    Assert(ram, "malloc ram failed");
  }
  reset_mem();
  boot_time_us = now_us();
}

void reset_mem(void) {
  memset(rom, 0, ROM_SIZE);
  memset(ram, 0, RAM_SIZE);
}

void load_image(const char *img_file) {
  if (img_file == NULL) {
    Log("No image is given");
    return;
  }
  FILE *fp = fopen(img_file, "rb");
  Assert(fp, "Can not open '%s'", img_file);
  fseek(fp, 0, SEEK_END);
  long size = ftell(fp);
  fseek(fp, 0, SEEK_SET);
  Assert(size >= 0 && (uint64_t)size <= ROM_SIZE, "Image too large: %ld", size);
  int ret = fread(rom, size, 1, fp);
  Assert(ret == 1, "Read image failed: %s", img_file);
  fclose(fp);
  Log("The image is %s, size = %ld", img_file, size);
}

uint8_t *guest_to_host(paddr_t addr) {
  if (addr >= ROM_BASE && addr < ROM_BASE + ROM_SIZE) {
    return rom + (addr - ROM_BASE);
  }
  if (addr >= RAM_BASE && addr < RAM_BASE + RAM_SIZE) {
    return ram + (addr - RAM_BASE);
  }
  panic("guest_to_host out of bound: " FMT_PADDR, addr);
}

static word_t host_read_unaligned(const uint8_t *base, int len) {
  word_t ret = 0;
  memcpy(&ret, base, len);
  return ret;
}

static void host_write_unaligned(uint8_t *base, int len, word_t data) {
  memcpy(base, &data, len);
}

static word_t mmio_read(paddr_t addr, int len) {
  (void)len;
  if (addr == SERIAL_IIR) {
    return 0xc4;
  }
  if (addr == RTC_ADDR) {
    return (word_t)(now_us() - boot_time_us);
  }
  if (addr == RTC_ADDR + 4) {
    return (word_t)((now_us() - boot_time_us) >> 32);
  }
  Log("Unhandled mmio read addr=" FMT_PADDR ", len=%d", addr, len);
  return 0;
}

static void mmio_write(paddr_t addr, int len, word_t data) {
  if (addr == SERIAL_PORT) {
    (void)len;
#ifndef REF_DIFFTEST_SILENT
    putchar((char)(data & 0xff));
    fflush(stdout);
#endif
    return;
  }
  Log("Unhandled mmio write addr=" FMT_PADDR ", len=%d, data=" FMT_WORD, addr, len, data);
}

word_t paddr_read(paddr_t addr, int len) {
  if (addr >= ROM_BASE && addr + len <= ROM_BASE + ROM_SIZE) {
    return host_read_unaligned(rom + (addr - ROM_BASE), len);
  }
  if (addr >= RAM_BASE && addr + len <= RAM_BASE + RAM_SIZE) {
    return host_read_unaligned(ram + (addr - RAM_BASE), len);
  }
  return mmio_read(addr, len);
}

void paddr_write(paddr_t addr, int len, word_t data) {
  if (addr >= RAM_BASE && addr + len <= RAM_BASE + RAM_SIZE) {
    host_write_unaligned(ram + (addr - RAM_BASE), len, data);
    return;
  }
  if (addr >= ROM_BASE && addr + len <= ROM_BASE + ROM_SIZE) {
    panic("write to ROM addr=" FMT_PADDR " at pc=" FMT_WORD, addr, cpu.pc);
  }
  mmio_write(addr, len, data);
}

word_t vaddr_ifetch(vaddr_t addr, int len) { return paddr_read(addr, len); }
word_t vaddr_read(vaddr_t addr, int len) { return paddr_read(addr, len); }
void vaddr_write(vaddr_t addr, int len, word_t data) { paddr_write(addr, len, data); }

