#include <am.h>
#include <klib.h>
#include <stdint.h>

static void test_byte(uintptr_t start, uintptr_t end) {
  volatile uint8_t *p;
  uintptr_t addr;
  for (addr = start; addr < end; addr += 1) {
    p = (volatile uint8_t *)addr;
    *p = (uint8_t)(addr & 0xff);
  }
  for (addr = start; addr < end; addr += 1) {
    p = (volatile uint8_t *)addr;
    if (*p != (uint8_t)(addr & 0xff)) halt(1);
  }
}

static void test_half(uintptr_t start, uintptr_t end) {
  uintptr_t addr = (start + 1) & ~(uintptr_t)1;
  for (; addr + 2 <= end; addr += 2) {
    *(volatile uint16_t *)addr = (uint16_t)(addr & 0xffff);
  }
  addr = (start + 1) & ~(uintptr_t)1;
  for (; addr + 2 <= end; addr += 2) {
    if (*(volatile uint16_t *)addr != (uint16_t)(addr & 0xffff)) halt(2);
  }
}

static void test_word(uintptr_t start, uintptr_t end) {
  uintptr_t addr = (start + 3) & ~(uintptr_t)3;
  for (; addr + 4 <= end; addr += 4) {
    *(volatile uint32_t *)addr = (uint32_t)addr;
  }
  addr = (start + 3) & ~(uintptr_t)3;
  for (; addr + 4 <= end; addr += 4) {
    if (*(volatile uint32_t *)addr != (uint32_t)addr) halt(3);
  }
}

static void test_dword(uintptr_t start, uintptr_t end) {
  uintptr_t addr = (start + 7) & ~(uintptr_t)7;
  for (; addr + 8 <= end; addr += 8) {
    *(volatile uint64_t *)addr = (uint64_t)addr;
  }
  addr = (start + 7) & ~(uintptr_t)7;
  for (; addr + 8 <= end; addr += 8) {
    if (*(volatile uint64_t *)addr != (uint64_t)addr) halt(4);
  }
}

int main(const char *args) {
  (void)args;
  uintptr_t start = 0xa1000000u;
  uintptr_t end = start + 1024u * 1024u * 32u;
  test_byte(start, end);
  test_half(start, end);
  test_word(start, end);
  test_dword(start, end);
  halt(0);
  return 0;
}
