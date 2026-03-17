#include "cpu.h"
#include "engine.h"
#include "isa.h"
#include "memory.h"

CPU_state cpu = {};
uint64_t g_nr_guest_inst = 0;

void init_cpu(void) {
  memset(&cpu, 0, sizeof(cpu));
  cpu.pc = ROM_BASE;
  cpu.csr[CSR_MSTATUS] = 0x1800;
  engine_state.state = ENGINE_RUNNING;
  engine_state.halt_pc = cpu.pc;
  engine_state.halt_ret = 0;
  g_nr_guest_inst = 0;
}

void set_nemu_state(int state, vaddr_t pc, int halt_ret) {
  set_engine_state(state, pc, halt_ret);
}

void invalid_inst(vaddr_t thispc) {
  error_log("Invalid instruction at pc = " FMT_WORD, thispc);
  set_engine_state(ENGINE_ABORT, thispc, 1);
}

void cpu_exec_once(void) {
  if (!engine_is_running()) {
    return;
  }
  Decode s = {.pc = cpu.pc, .snpc = cpu.pc, .dnpc = cpu.pc};
  isa_exec_once(&s);
  cpu.pc = s.dnpc;
  cpu.gpr[0] = 0;
  g_nr_guest_inst++;

  if (s.isa.inst == 0x0000006f && s.dnpc == s.pc) {
    set_engine_state(ENGINE_END, s.pc, cpu.gpr[10]);
    return;
  }

  const EngineArgs *args = engine_args();
  if (args->max_inst > 0 && g_nr_guest_inst >= args->max_inst) {
    set_engine_state(ENGINE_ABORT, s.pc, 1);
    Log("Max instruction count reached: %lu", g_nr_guest_inst);
  }
}

void cpu_exec(uint64_t n) {
  if (!engine_is_running()) {
    printf("Simulation has finished, please restart\n");
    return;
  }
  if (n == 0) {
    while (engine_is_running()) {
      cpu_exec_once();
    }
  } else {
    while (n-- > 0 && engine_is_running()) {
      cpu_exec_once();
    }
    if (engine_is_running()) {
      engine_state.state = ENGINE_ABORT;
      engine_state.halt_pc = cpu.pc;
      engine_state.halt_ret = 1;
    }
  }
}
