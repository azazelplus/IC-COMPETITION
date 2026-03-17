#ifndef __CPU_H__
#define __CPU_H__

#include "common.h"

extern uint64_t cycles;
extern uint64_t instcnt;

extern const char *gprs_name[];
extern const char *csrs_name[];
extern const int csr_idx[];
enum {
  MSTATUS,
  MCYCLE,
  MCYCLEH,
  MCAUSE,
  MTVEC,
  MEPC,
  MVENDORID,
  MARCHID,
  NR_CSR
};

typedef struct {
  word_t gpr[32];
  word_t csr[NR_CSR];
  vaddr_t pc;
} CPU_state;
extern CPU_state cpu;

void init_cpu(char *wave_file_path);
void cpu_exec_cycle();
void cpu_exec_inst();
word_t cpu_get_gpr(int idx);
void close_cpu();

#endif