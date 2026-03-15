#include "common.h"
#include "cpu.h"
#include "debugger.h"
#include "engine.h"

void engine_close() {
  close_cpu();
  IFDEF(CONFIG_SDB, close_sdb());
  IFDEF(CONFIG_LOG, close_log());
  IFDEF(CONFIG_DIFFTEST, close_difftest());
  Log("%s at pc = " FMT_WORD,
      (engine_state.state == ENGINE_ABORT
           ? ANSI_FMT("ABORT", ANSI_FG_RED)
           : (engine_state.halt_ret == 0
                  ? ANSI_FMT("HIT GOOD TRAP", ANSI_FG_GREEN)
                  : ANSI_FMT("HIT BAD TRAP", ANSI_FG_RED))),
      engine_state.halt_pc);
  close_inst_profile_log();
  close_common_log();
}