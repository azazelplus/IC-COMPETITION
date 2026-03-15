#include "trace.h"
#include "cpu.h"

#include "VTop.h"
#include "verilated.h"
#include <cassert>
#include <cstring>

extern VTop *top;

inst_trace_info_t inst_fifo[TRACE_BUFFER_SIZE] = {};
inst_trace_info_t *retired_inst = nullptr;
static uint64_t inst_last_seen[TRACE_BUFFER_SIZE] = {};

static constexpr uint64_t kTraceEntryTimeout = 4096;

static inline int inst_index(inst_trace_info_t *inst) {
  return static_cast<int>(inst - inst_fifo);
}

static inline void clear_inst(inst_trace_info_t *inst) {
  int idx = inst_index(inst);
  memset(inst, 0, sizeof(*inst));
  inst->stage = Invalid;
  inst->state = Stall;
  inst->type = Other;
  inst_last_seen[idx] = 0;
}

static inline void touch_inst(inst_trace_info_t *inst) {
  inst_last_seen[inst_index(inst)] = cycles;
}

static void reclaim_stale_insts() {
  for (int i = 0; i < TRACE_BUFFER_SIZE; i++) {
    if (inst_fifo[i].stage == Invalid || &inst_fifo[i] == retired_inst) {
      continue;
    }
    if (inst_last_seen[i] == 0) {
      continue;
    }
    if (cycles - inst_last_seen[i] > kTraceEntryTimeout) {
      clear_inst(&inst_fifo[i]);
    }
  }
}

static inst_trace_info_t *find_inst(uint64_t inst_id) {
  for (int i = 0; i < TRACE_BUFFER_SIZE; i++) {
    if (inst_fifo[i].stage != Invalid && inst_fifo[i].inst_id == inst_id) {
      return &inst_fifo[i];
    }
  }
  return nullptr;
}

static inst_trace_info_t *alloc_inst(uint64_t inst_id) {
  inst_trace_info_t *inst = find_inst(inst_id);
  if (inst != nullptr) {
    return inst;
  }
  for (int i = 0; i < TRACE_BUFFER_SIZE; i++) {
    if (inst_fifo[i].stage == Invalid) {
      clear_inst(&inst_fifo[i]);
      inst_fifo[i].inst_id = inst_id;
      touch_inst(&inst_fifo[i]);
      return &inst_fifo[i];
    }
  }
  reclaim_stale_insts();
  for (int i = 0; i < TRACE_BUFFER_SIZE; i++) {
    if (inst_fifo[i].stage == Invalid) {
      clear_inst(&inst_fifo[i]);
      inst_fifo[i].inst_id = inst_id;
      touch_inst(&inst_fifo[i]);
      return &inst_fifo[i];
    }
  }
  Assert(0, "No free trace entry for inst_id=%lu", inst_id);
  return nullptr;
}

static inline void wbtrace() {
  if (!top->io_wbDebugInfo_end) {
    return;
  }

  inst_trace_info_t *inst = find_inst(top->io_wbDebugInfo_inst_id);
  if (inst == nullptr || inst->stage != LS || inst->state != Stall) {
    return;
  }

  touch_inst(inst);
  inst->stage = WB;
  inst->state = Running;
  inst->stage_cost[WB]++;
  inst->state = Stall;
  retired_inst = inst;
}

static inline void lstrace() {
  uint64_t inst_id = top->io_lsDebugInfo_inst_id;
  uint8_t begin = top->io_lsDebugInfo_begin;
  uint8_t end = top->io_lsDebugInfo_end;
  inst_trace_info_t *inst = find_inst(inst_id);

  if (inst == nullptr) {
    return;
  }

  if (begin) {
    touch_inst(inst);
    if (inst->stage == EX && inst->state == Stall) {
      inst->stage = LS;
      inst->state = Running;
    }
  }

  if (inst->stage == LS && inst->state == Running) {
    touch_inst(inst);
    inst->stage_cost[LS]++;
    if (end) {
      inst->state = Stall;
    }
    return;
  }

  if (!begin && end && inst->stage == EX && inst->state == Stall) {
    touch_inst(inst);
    inst->stage = LS;
    inst->state = Stall;
    inst->stage_cost[LS]++;
  }
}

static inline void extrace() {
  if (!top->io_exDebugInfo_begin || !top->io_exDebugInfo_end) {
    return;
  }

  inst_trace_info_t *inst = find_inst(top->io_exDebugInfo_inst_id);
  if (inst == nullptr || inst->stage != ID || inst->state != Stall) {
    return;
  }

  touch_inst(inst);
  inst->stage = EX;
  inst->state = Running;
  inst->stage_cost[EX]++;
  inst->state = Stall;
}

static inline void idtrace() {
  if (!top->io_idDebugInfo_begin || !top->io_idDebugInfo_end) {
    return;
  }

  inst_trace_info_t *inst = find_inst(top->io_idDebugInfo_inst_id);
  if (inst == nullptr || inst->stage != IF || inst->state != Stall) {
    return;
  }

  touch_inst(inst);
  inst->stage = ID;
  inst->state = Running;
  inst->stage_cost[ID]++;
  inst->state = Stall;
}

static inline void iftrace() {
  uint64_t inst_id = top->io_ifDebugInfo_inst_id;
  uint8_t begin = top->io_ifDebugInfo_begin;
  uint8_t end = top->io_ifDebugInfo_end;
  inst_trace_info_t *inst = find_inst(inst_id);

  if (begin) {
    inst = alloc_inst(inst_id);
    touch_inst(inst);
    inst->stage = IF;
    inst->state = Running;
    inst->pc = 0;
    inst->inst = 0;
  }

  if (inst == nullptr || inst->stage != IF || inst->state != Running) {
    return;
  }

  touch_inst(inst);
  inst->stage_cost[IF]++;
  if (end) {
    inst->state = Stall;
    inst->pc = top->io_ifDebugInfo_pc;
    inst->inst = top->io_ifDebugInfo_inst;
  }
}

void trace_step() {
  if (retired_inst != nullptr) {
    clear_inst(retired_inst);
    retired_inst = nullptr;
  }
  reclaim_stale_insts();
  wbtrace();
  lstrace();
  extrace();
  idtrace();
  iftrace();
}
