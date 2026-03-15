#include <stdint.h>
// first stage bootloader
__attribute__((section(".entry.fsbl"), used)) void _fsbl() {
  // 复制 ssbl 段从 ROM 到 RAM
  extern char _ssbl_load[], _ssbl_start[], _ssbl_end[];
  uint64_t *d = (uint64_t *)_ssbl_start;
  uint64_t *s = (uint64_t *)_ssbl_load;
  uint64_t *end = (uint64_t *)_ssbl_end;
  while (d < end)
    *d++ = *s++;
}

// second stage bootloader
__attribute__((section(".entry.ssbl"), used)) void _ssbl() {
  // 复制 .text 段从 ROM 到 RAM
  extern char _text_load[], _text_start[], _text_end[];
  uint64_t *d = (uint64_t *)_text_start;
  uint64_t *s = (uint64_t *)_text_load;
  uint64_t *end = (uint64_t *)_text_end;
  while (d < end)
    *d++ = *s++;

  // 复制 .rodata 段从 ROM 到 RAM
  extern char _rodata_load[], _rodata_start[], _rodata_end[];
  d = (uint64_t *)_rodata_start;
  s = (uint64_t *)_rodata_load;
  end = (uint64_t *)_rodata_end;
  while (d < end)
    *d++ = *s++;

  // 复制 .data 段从 ROM 到 RAM
  extern char _data_load[], _data_start[], _data_end[];
  d = (uint64_t *)_data_start;
  s = (uint64_t *)_data_load;
  end = (uint64_t *)_data_end;
  while (d < end)
    *d++ = *s++;

  // 清零 .bss 段
  extern char _bss_start[], _bss_end[];
  d = (uint64_t *)_bss_start;
  end = (uint64_t *)_bss_end;
  while (d < end)
    *d++ = 0;
}