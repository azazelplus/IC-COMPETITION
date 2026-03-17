#include "difftest.h"
#include "engine.h"
#include "isa.h"
#include "memory.h"

__EXPORT void difftest_memcpy(paddr_t addr, void *buf, size_t n, bool direction) {
  uint8_t *ptr = (uint8_t *)buf;
  for (size_t i = 0; i < n; i++) {
    if (direction == DIFFTEST_TO_REF) {
      uint8_t val = ptr[i];
      if (addr + i >= ROM_BASE && addr + i < ROM_BASE + ROM_SIZE) {
        guest_to_host(addr + i)[0] = val;
      } else {
        paddr_write(addr + i, 1, val);
      }
    } else {
      ptr[i] = (uint8_t)paddr_read(addr + i, 1);
    }
  }
}

__EXPORT void difftest_regcpy(void *dut, bool direction) {
  difftest_regs_t *regs = (difftest_regs_t *)dut;
  if (direction == DIFFTEST_TO_REF) {
    cpu = *regs;
    cpu.gpr[0] = 0;
  } else {
    *regs = cpu;
  }
}

__EXPORT void difftest_exec(uint64_t n) {
  while (n-- > 0 && engine_is_running()) {
    cpu_exec_once();
  }
}

__EXPORT void difftest_raise_intr(word_t NO) {
  cpu.pc = isa_raise_intr(NO, cpu.pc);
}

__EXPORT void difftest_init(int port) {
  (void)port;
  init_mem();
  init_cpu();
  init_isa();
}
