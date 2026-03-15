#ifndef __TRACE_H__
#define __TRACE_H__

#include <cstdint>

#include "common.h"

enum state_t { Stall, Running };
enum stage_t { Invalid, IF, ID, EX, LS, WB, NR_STAGE };
enum inst_type_t { Load, Store, Branch, Jump, Compute, Other, NR_TYPE };

// 单指令追踪信息
typedef struct {
  enum state_t state;            // 当前指令当前阶段的状态
  enum stage_t stage;            // 当前指令所在的阶段
  enum inst_type_t type;         // 当前指令的类型
  word_t pc;                     // 当前指令的地址
  word_t inst;                   // 当前指令的机器码
  uint64_t inst_id;              // 当前指令的ID
  uint32_t stage_cost[NR_STAGE]; // 不同阶段消耗的周期数
} inst_trace_info_t;

// 流水线中同时存在多条指令的追踪信息，还包含一个退休指令，因此比真实阶段数多一个
extern inst_trace_info_t inst_fifo[NR_STAGE];
// 退休指令的追踪信息
extern inst_trace_info_t *retired_inst;

void trace_step();

#endif