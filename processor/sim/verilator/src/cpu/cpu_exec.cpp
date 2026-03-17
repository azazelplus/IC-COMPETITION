#include "common.h"
#include "cpu.h"
#include "debugger.h"
#include "engine.h"
#include "trace.h"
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

word_t cpu_get_gpr(int idx) {
  Assert(idx >= 0 && idx < 32, "Invalid gpr index %d", idx);
  top->io_debugReadAddress = idx;
  top->eval();
  return top->io_debugReadData;
}

void cpu_exec_cycle() {
  top->clock = 0;
  top->eval();
  contextp->timeInc(5);
  IFDEF(CONFIG_WAVE, tfp->dump(contextp->time()););
  top->clock = 1;
  top->eval();
  contextp->timeInc(5);
  IFDEF(CONFIG_WAVE, tfp->dump(contextp->time()););
  IFDEF(CONFIG_DEVICE, nvboard_update(););
  cycles++;
  if (CONFIG_MAX_TIME > 0 && cycles > CONFIG_MAX_TIME) {
    Log("Time out at cycle = %ld", cycles);
    set_engine_state(ENGINE_ABORT, 0, ENGINE_ABORT);
  }
}

void cpu_exec_inst() {
  while (engine_is_running()) {
    cpu_exec_cycle();
    trace_step();
    if (retired_inst)
      break;
  }
  if (retired_inst != nullptr) {
    inst_profile_log_step();
  }
  /*
  if (retired_inst != nullptr)
    printf("Retired Inst: Cycles=%ld, PC=0x%08x, inst=0x%08x, ifcost=%d, "
           "memcost=%d\n",
           cycles, retired_inst->pc, retired_inst->inst,
           retired_inst->stage_cost[IF], retired_inst->stage_cost[LS]);*/
  if (retired_inst != nullptr && retired_inst->inst == 0x0000006F) {
    set_engine_state(ENGINE_END, retired_inst->pc, cpu_get_gpr(10));
  }
  if (CONFIG_MAX_INST > 0 && instcnt > CONFIG_MAX_INST) {
    Log("Time out at instcnt = %ld", instcnt);
    set_engine_state(ENGINE_ABORT, 0, ENGINE_ABORT);
  }
  instcnt++;
}