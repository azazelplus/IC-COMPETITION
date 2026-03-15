#include "../npc.h"
#include <am.h>
#include <klib.h>
#include <stdint.h>

void __am_gpu_init() {}

void __am_gpu_config(AM_GPU_CONFIG_T *cfg) {
  *cfg = (AM_GPU_CONFIG_T){.present = true,
                           .has_accel = false,
                           .width = 640,
                           .height = 480,
                           .vmemsz = 0};
}

void __am_gpu_fbdraw(AM_GPU_FBDRAW_T *ctl) {
  const int w = 1024;
  uint32_t *pixels = ctl->pixels;
  uintptr_t addr0 = FB_ADDR + ctl->y * w * 4 + ctl->x * 4;
  // printf("x=%d y=%d addr0=%d\n", ctl->x, ctl->y, addr0);
  // printf("pixels=%d\n", *pixels);
  for (int i = 0; i < ctl->h; i++) {
    uintptr_t addr = addr0 + i * w * 4;
    for (int j = 0; j < ctl->w; j++) {
      outl(addr, *(pixels++));
      addr += 4;
    }
  }
}

void __am_gpu_status(AM_GPU_STATUS_T *status) { status->ready = true; }
