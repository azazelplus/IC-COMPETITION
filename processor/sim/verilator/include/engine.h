#ifndef __ENGINE_H__
#define __ENGINE_H__

#include "common.h"

enum { ENGINE_RUNNING, ENGINE_END, ENGINE_ABORT, ENGINE_QUIT };

typedef struct {
  volatile int state;
  vaddr_t halt_pc;
  uint32_t halt_ret;
} EngineState;

extern EngineState engine_state;

void engine_init(int argc, char *argv[]);
void engine_start();
void engine_close();

static inline bool engine_ret_good() {
  return (engine_state.state == ENGINE_END && engine_state.halt_ret == 0) ||
         (engine_state.state == ENGINE_QUIT);
}
static inline bool engine_is_running() {
  return engine_state.state == ENGINE_RUNNING;
}
static inline void set_engine_state(int state, vaddr_t pc, int halt_ret) {
  engine_state.state = state;
  engine_state.halt_pc = pc;
  engine_state.halt_ret = halt_ret;
}

#endif
