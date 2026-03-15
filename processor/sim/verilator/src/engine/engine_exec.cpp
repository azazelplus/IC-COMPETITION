#include "common.h"
#include "cpu.h"
#include "debugger.h"
#include "engine.h"

static void engine_exec_once() {
  cpu_exec_inst();
  if (engine_state.state != ENGINE_RUNNING) {
    return;
  }
  IFDEF(CONFIG_SDB, sdb_step());
  IFDEF(CONFIG_LOG, log_step());
  IFDEF(CONFIG_DIFFTEST, difftest_step());
}

void engine_exec(uint64_t n) {
  if (!engine_is_running()) {
    printf("Simulation has finished, please restart\n");
    return;
  }
  if (n == 0) {
    while (engine_state.state == ENGINE_RUNNING) {
      engine_exec_once();
    }
  } else {
    for (; n > 0; n--) {
      engine_exec_once();
      if (engine_state.state != ENGINE_RUNNING)
        break;
    }
  }
}

void engine_start() {
#if defined(CONFIG_SDB)
  sdb_mainloop();
#else
  engine_exec(0);
#endif
}
