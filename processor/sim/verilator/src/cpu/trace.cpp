#include "trace.h"
#include "cpu.h"

#include "VTop.h"
#include "verilated.h"
#include <cassert>

extern VTop *top;

inst_trace_info_t inst_fifo[NR_STAGE] = {};
inst_trace_info_t *retired_inst = nullptr;

// 追踪指令是否完成了写回阶段
static bool inst_end_flag;

// 如果当前阶段有指令，则本周期处理这个指令
// 否则检查其它阶段有没有已经完成了前一个阶段但还没有进入当前阶段的指令
// 如果有则切换到当前阶段并处理这个指令
static inst_trace_info_t *switch_stage(enum stage_t from, enum stage_t to) {
  for (int i = 0; i < NR_STAGE; i++) {
    if (inst_fifo[i].stage == to) {
      return &inst_fifo[i];
    }
  }
  for (int i = 0; i < NR_STAGE; i++) {
    if (inst_fifo[i].stage == from && inst_fifo[i].state == Stall) {
      inst_fifo[i].stage = to;
      inst_fifo[i].state = Running;
      return &inst_fifo[i];
    }
  }
  return nullptr;
}

static inline void wbtrace() {
  uint8_t end = top->io_wbDebugInfo_end;
  inst_trace_info_t *hit_inst_entry = switch_stage(LS, WB);
  if (hit_inst_entry == nullptr) {
    return;
  }
  if (hit_inst_entry->state == Running) {
    hit_inst_entry->stage_cost[WB]++;
    if (end) {
      hit_inst_entry->state = Stall;
      retired_inst = hit_inst_entry;
    }
  }
}
static inline void lstrace() {
  uint8_t end = top->io_lsDebugInfo_end;
  inst_trace_info_t *hit_inst_entry = switch_stage(EX, LS);
  if (hit_inst_entry == nullptr)
    return;
  if (hit_inst_entry->state == Running) {
    hit_inst_entry->stage_cost[LS]++;
    if (end)
      hit_inst_entry->state = Stall;
  }
}
static inline void extrace() {
  uint8_t end = top->io_exDebugInfo_end;
  inst_trace_info_t *hit_inst_entry = switch_stage(ID, EX);
  if (hit_inst_entry == nullptr)
    return;
  if (hit_inst_entry->state == Running) {
    hit_inst_entry->stage_cost[EX]++;
    if (end)
      hit_inst_entry->state = Stall;
  }
}
static inline void idtrace() {
  uint8_t end = top->io_idDebugInfo_end;
  inst_trace_info_t *hit_inst_entry = switch_stage(IF, ID);
  if (hit_inst_entry == nullptr)
    return;
  if (hit_inst_entry->state == Running) {
    hit_inst_entry->stage_cost[ID]++;
    if (end)
      hit_inst_entry->state = Stall;
  }
}
static inline void iftrace() {
  uint8_t begin = top->io_ifDebugInfo_begin;
  uint8_t end = top->io_ifDebugInfo_end;
  static inst_trace_info_t *hit_inst_entry = nullptr;
  if (begin) {
    hit_inst_entry = switch_stage(Invalid, IF);
  }
  Assert(hit_inst_entry, "No inst in IF stage!");
  if (hit_inst_entry->state == Running) {
    hit_inst_entry->stage_cost[IF]++;
    if (end) {
      hit_inst_entry->state = Stall;
      hit_inst_entry->pc = top->io_ifDebugInfo_pc;
      hit_inst_entry->inst = top->io_ifDebugInfo_inst;
    }
  }
}

void trace_step() {
  // 给上周期退休的指令打上无效标记
  if (retired_inst) {
    retired_inst->stage = Invalid;
    retired_inst->stage_cost[IF] = 0;
    retired_inst->stage_cost[ID] = 0;
    retired_inst->stage_cost[EX] = 0;
    retired_inst->stage_cost[LS] = 0;
    retired_inst->stage_cost[WB] = 0;
    retired_inst = nullptr;
  }
  wbtrace();
  lstrace();
  extrace();
  idtrace();
  iftrace();
}