#ifndef __REFC_ISA_H__
#define __REFC_ISA_H__

#include "common.h"
#include "cpu.h"

typedef struct {
  uint32_t inst;
} riscv32_ISADecodeInfo;

typedef riscv32_ISADecodeInfo ISADecodeInfo;

typedef struct Decode {
  vaddr_t pc;
  vaddr_t snpc;
  vaddr_t dnpc;
  ISADecodeInfo isa;
} Decode;

void init_isa(void);
int isa_exec_once(Decode *s);
vaddr_t isa_raise_intr(word_t NO, vaddr_t epc);

#endif
