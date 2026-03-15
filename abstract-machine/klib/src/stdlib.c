#include <am.h>
#include <klib-macros.h>
#include <klib.h>
#if !defined(__ISA_NATIVE__) || defined(__NATIVE_USE_KLIB__)

static unsigned long int next = 1;
#define XLEN MUXDEF(__ISA_NATIVE__, 64, __riscv_xlen)

int rand(void) {
  // RAND_MAX assumed to be 32767
  next = next * 1103515245 + 12345;
  return (unsigned int)(next / 65536) % 32768;
}

void srand(unsigned int seed) { next = seed; }

int abs(int x) { return (x < 0 ? -x : x); }

int atoi(const char *nptr) {
  int x = 0;
  while (*nptr == ' ') {
    nptr++;
  }
  while (*nptr >= '0' && *nptr <= '9') {
    x = x * 10 + *nptr - '0';
    nptr++;
  }
  return x;
}

void *malloc(size_t size) {
  static char *brk = NULL;
  char *old_brk;
  if (brk == NULL)
    old_brk = (char *)heap.start;
  else
    old_brk = brk;
  brk = (char *)ROUNDUP(old_brk + size, 8);
  return (IN_RANGE((void *)brk, heap)) ? old_brk : NULL;
}

void free(void *ptr) {}

#endif
