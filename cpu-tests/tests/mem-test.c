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
    uint8_t expected = (uint8_t)(addr & 0xff);
    uint8_t actual = *p;
    if (actual != expected) {
      halt(1);
    }
  }
}

static void test_half(uintptr_t start, uintptr_t end) {
  uintptr_t addr = (start + 1) & ~(uintptr_t)1;
  volatile uint16_t *p;

  for (; addr + 2 <= end; addr += 2) {
    p = (volatile uint16_t *)addr;
    *p = (uint16_t)(addr & 0xffff);
  }

  addr = (start + 1) & ~(uintptr_t)1;
  for (; addr + 2 <= end; addr += 2) {
    p = (volatile uint16_t *)addr;
    uint16_t expected = (uint16_t)(addr & 0xffff);
    uint16_t actual = *p;
    if (actual != expected) {
      halt(2);
    }
  }
}


static void test_word(uintptr_t start, uintptr_t end) {
  uintptr_t addr = (start + 3) & ~(uintptr_t)3;
  volatile uint32_t *p;

  for (; addr + 4 <= end; addr += 4) {
    p = (volatile uint32_t *)addr;
    *p = (uint32_t)addr;
  }

  addr = (start + 3) & ~(uintptr_t)3;
  for (; addr + 4 <= end; addr += 4) {
    p = (volatile uint32_t *)addr;
    uint32_t expected = (uint32_t)addr;
    uint32_t actual = *p;
    if (actual != expected) {
      halt(3);
    }
  }
}


static void test_dword(uintptr_t start, uintptr_t end) {
  uintptr_t addr = (start + 7) & ~(uintptr_t)7;
  volatile uint64_t *p;

  for (; addr + 8 <= end; addr += 8) {
    p = (volatile uint64_t *)addr;
    *p = (uint64_t)addr;
  }

  addr = (start + 7) & ~(uintptr_t)7;
  for (; addr + 8 <= end; addr += 8) {
    p = (volatile uint64_t *)addr;
    uint64_t expected = (uint64_t)addr;
    uint64_t actual = *p;
    if (actual != expected) {
      halt(4);
    }
  }
}


int main(const char *args) {
  uintptr_t start;
  uintptr_t end;

#ifdef __ARCH_RISCV32E_YSYXSOC
  start = 0xa1000000u;
  end = start + 1024*1024*32;
#else
  start = (uintptr_t)heap.start;
  end   = (uintptr_t)heap.end;
  if (end > start + 65536u) {
    end = start + 65536u;
  }
#endif

  //printf("mem-test range: [0x%lx, 0x%lx)\n", (unsigned long)start, (unsigned long)end);

  //printf("[mem-test] byte start\n");
  test_byte(start, end);
 // printf("[mem-test] byte done\n");

  //printf("[mem-test] half start\n");
  test_half(start, end);
  //printf("[mem-test] half done\n");

 // printf("[mem-test] word start\n");
  test_word(start, end);
 // printf("[mem-test] word done\n");

 // printf("[mem-test] dword start\n");
  test_dword(start, end);
 // printf("[mem-test] dword done\n");
//  printf("[mem-test] PASS\n");

  halt(0);
  return 0;
}

