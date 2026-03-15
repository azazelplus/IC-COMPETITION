#include "common.h"
#include "cpu.h"
#ifdef CONFIG_DEVICE
#include <nvboard.h>
void nvboard_bind_all_pins(VTop *top);
#endif

#include "VTop.h"
#include <verilated.h>
#include <verilated_fst_c.h>

extern VerilatedContext *contextp;
extern VTop *top;
#ifdef CONFIG_WAVE
extern VerilatedFstC *tfp;
#endif

void close_cpu() {
  IFDEF(CONFIG_WAVE, tfp->close());
  IFDEF(CONFIG_DEVICE, nvboard_quit());

  delete top;
  delete contextp;
  IFDEF(CONFIG_WAVE, delete tfp);

  Log("cpu time spent = %ld cycles, %ld instructions.", cycles, instcnt);
  Log("The IPC = %f", (double)instcnt / cycles);
}