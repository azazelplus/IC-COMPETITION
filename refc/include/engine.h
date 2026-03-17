#ifndef __REFC_ENGINE_H__
#define __REFC_ENGINE_H__

#include "common.h"

enum { ENGINE_RUNNING, ENGINE_END, ENGINE_ABORT, ENGINE_QUIT };

typedef struct {
  volatile int state;
  vaddr_t halt_pc;
  uint32_t halt_ret;
} EngineState;

typedef struct {
  const char *image_file;
  const char *output_dir;
  uint64_t max_inst;
} EngineArgs;

extern EngineState engine_state;

void engine_init(int argc, char *argv[]);
void engine_start(void);
void engine_close(void);
const EngineArgs *engine_args(void);

static inline bool engine_is_running(void) { return engine_state.state == ENGINE_RUNNING; }
static inline bool engine_ret_good(void) { return engine_state.state == ENGINE_END && engine_state.halt_ret == 0; }
static inline void set_engine_state(int state, vaddr_t pc, int halt_ret) {
  engine_state.state = state;
  engine_state.halt_pc = pc;
  engine_state.halt_ret = halt_ret;
}

#endif
