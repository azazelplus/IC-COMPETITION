#include "common.h"
#include "cpu.h"
#ifdef CONFIG_DEVICE
#include <nvboard.h>
void nvboard_bind_all_pins(VTop *top);
#endif

#include "VTop.h"
#include "verilated.h"
#include "verilated_fst_c.h"

VerilatedContext *contextp;
VTop *top = nullptr;
#ifdef CONFIG_WAVE
VerilatedFstC *tfp = nullptr;
#endif
uint64_t cycles = 0;
uint64_t instcnt = 0;

void init_cpu(char *wave_file_path) {
  contextp = new VerilatedContext;
  top = new VTop{contextp};
  top->io_debugReadAddress = 0;
#ifdef CONFIG_WAVE
  assert(wave_file_path);
  tfp = new VerilatedFstC;
  Verilated::traceEverOn(true);
  top->trace(tfp, 99);
  char wave_file[256];
  snprintf(wave_file, sizeof(wave_file), "%s/wave.fst", wave_file_path);
  tfp->open(wave_file);
  Log("Waveform is written to %s", wave_file);
#endif
#ifdef CONFIG_DEVICE
  nvboard_bind_all_pins(top);
  nvboard_init();
#endif

  top->reset = 1;
  for (int i = 0; i < 10; i++)
    cpu_exec_cycle();
  top->reset = 0;
}