#include "common.h"
#include "debugger.h"
#include "trace.h"

#include <cerrno>
#include <cstdio>
#include <cstring>
#include <sys/stat.h>
#include <sys/types.h>

static FILE *inst_profile_fp = nullptr;
static uint64_t type_inst_cnt[NR_TYPE] = {};
static uint64_t type_stage_cycles[NR_TYPE][NR_STAGE] = {};

static const char *inst_type_name(enum inst_type_t type) {
  switch (type) {
  case Compute:
    return "Compute";
  case Load:
    return "Load";
  case Store:
    return "Store";
  case Branch:
    return "Branch";
  case Jump:
    return "Jump";
  case Other:
  default:
    return "Other";
  }
}

static enum inst_type_t decode_inst_type(word_t inst) {
  uint32_t opcode = inst & 0x7f;
  switch (opcode) {
  case 0x03:
    return Load;
  case 0x23:
    return Store;
  case 0x63:
    return Branch;
  case 0x67:
  case 0x6f:
    return Jump;
  case 0x13:
  case 0x17:
  case 0x1b:
  case 0x33:
  case 0x37:
  case 0x3b:
    return Compute;
  default:
    return Other;
  }
}

static void create_result_dir() {
  if (mkdir("./result", 0755) != 0 && errno != EEXIST) {
    Assert(0, "Can not create './result': %s", strerror(errno));
  }
}

static double avg_stage_cycles(enum inst_type_t type, enum stage_t stage) {
  if (type_inst_cnt[type] == 0) {
    return 0.0;
  }
  return (double)type_stage_cycles[type][stage] / (double)type_inst_cnt[type];
}

void init_inst_profile_log(const char *log_file_path) {
  (void)log_file_path;
  create_result_dir();
  memset(type_inst_cnt, 0, sizeof(type_inst_cnt));
  memset(type_stage_cycles, 0, sizeof(type_stage_cycles));
  inst_profile_fp = fopen("./result/log", "w");
  Assert(inst_profile_fp, "Can not open './result/log'");
}

void inst_profile_log_step() {
  if (retired_inst == nullptr) {
    return;
  }

  retired_inst->type = decode_inst_type(retired_inst->inst);
  type_inst_cnt[retired_inst->type]++;
  for (int stage = IF; stage < NR_STAGE; stage++) {
    type_stage_cycles[retired_inst->type][stage] += retired_inst->stage_cost[stage];
  }
}

void close_inst_profile_log() {
  if (inst_profile_fp == nullptr) {
    return;
  }

  static const enum inst_type_t report_order[] = {Compute, Load, Store,
                                                   Branch, Jump, Other};

  fprintf(inst_profile_fp, "Instruction type stage cycles:\n");
  fprintf(inst_profile_fp, "  %-8s %-8s %-8s %-8s %-8s %-8s\n", "Type", "IF",
          "ID", "EX", "LS", "WB");

  for (size_t i = 0; i < sizeof(report_order) / sizeof(report_order[0]); i++) {
    enum inst_type_t type = report_order[i];
    fprintf(inst_profile_fp,
            "  %-8s %-8.2f %-8.2f %-8.2f %-8.2f %-8.2f\n",
            inst_type_name(type), avg_stage_cycles(type, IF),
            avg_stage_cycles(type, ID), avg_stage_cycles(type, EX),
            avg_stage_cycles(type, LS), avg_stage_cycles(type, WB));
  }

  fflush(inst_profile_fp);
  fclose(inst_profile_fp);
  inst_profile_fp = nullptr;
}
