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

#define TRACE_BUFFER_SIZE 4096

// 仿真侧的指令追踪缓冲区，允许容纳被flush但尚未回收的指令
extern inst_trace_info_t inst_fifo[TRACE_BUFFER_SIZE];
// 退休指令的追踪信息
extern inst_trace_info_t *retired_inst;

void trace_step();

#endif