#include "npc.h"
#include <am.h>
#include <klib.h>

extern char _heap_start;
extern char _heap_end;
int main(const char *args);

Area heap = RANGE(&_heap_start, &_heap_end);
static const char mainargs[MAINARGS_MAX_LEN] =
    TOSTRING(MAINARGS_PLACEHOLDER); // defined in CFLAGS

void putch(char ch) { outb(SERIAL_PORT, ch); }

void halt(int code) {
  // 0x0000006f 是机器码对应的 jal x0, 0 (立即数为 0，即死循环跳到当前 PC)
  asm volatile("mv a0, %0; .word 0x0000006f" : : "r"(code));
  // should not reach here
  while (1)
    ;
}

void _trm_init() {
  // serial_init();
  printf("Hello, World!\n");
  int ret = main(mainargs);
  halt(ret);
}
