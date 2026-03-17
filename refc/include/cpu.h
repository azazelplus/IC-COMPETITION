#ifndef __REFC_CPU_H__
#define __REFC_CPU_H__

#include "common.h"

extern uint64_t g_nr_guest_inst;

enum {
  CSR_MSTATUS = 0,
  CSR_MTVEC = 1,
  CSR_MEPC = 2,
  CSR_MCAUSE = 3,
  NR_CSR = 4,
};

typedef struct {
  word_t gpr[32];
  word_t csr[NR_CSR];
  vaddr_t pc;
} CPU_state;

extern CPU_state cpu;

void init_cpu(void);
void cpu_exec(uint64_t n);
void cpu_exec_once(void);
void invalid_inst(vaddr_t thispc);
void set_nemu_state(int state, vaddr_t pc, int halt_ret);

static inline int checkCSR(int gr) {
  switch (gr) {
  case 0x300: return CSR_MSTATUS;
  case 0x305: return CSR_MTVEC;
  case 0x341: return CSR_MEPC;
  case 0x342: return CSR_MCAUSE;
  default: panic("Unknown csr %x", gr);
  }
}

#endif
