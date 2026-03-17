#include "cpu.h"
#include "debugger.h"
#include "engine.h"
#include "rom.h"
#include "trace.h"

#include <dlfcn.h>
#include <string>

namespace {

struct RefCPUState {
  word_t gpr[32];
  word_t csr[4];
  vaddr_t pc;
};

enum { DIFFTEST_TO_DUT, DIFFTEST_TO_REF };

using difftest_memcpy_t =
    void (*)(paddr_t addr, void *buf, size_t n, bool direction);
using difftest_regcpy_t = void (*)(void *dut, bool direction);
using difftest_exec_t = void (*)(uint64_t n);
using difftest_raise_intr_t = void (*)(word_t no);
using difftest_init_t = void (*)(int port);

void *handle = nullptr;
difftest_memcpy_t ref_difftest_memcpy = nullptr;
difftest_regcpy_t ref_difftest_regcpy = nullptr;
difftest_exec_t ref_difftest_exec = nullptr;
difftest_raise_intr_t ref_difftest_raise_intr = nullptr;
difftest_init_t ref_difftest_init = nullptr;
RefCPUState ref_regs = {};

const char *kGprNames[32] = {
    "x0 (zero)", "x1 (ra)",  "x2 (sp)",  "x3 (gp)",  "x4 (tp)",
    "x5 (t0)",   "x6 (t1)",  "x7 (t2)",  "x8 (s0)",  "x9 (s1)",
    "x10(a0)",   "x11(a1)",  "x12(a2)",  "x13(a3)",  "x14(a4)",
    "x15(a5)",   "x16(a6)",  "x17(a7)",  "x18(s2)",  "x19(s3)",
    "x20(s4)",   "x21(s5)",  "x22(s6)",  "x23(s7)",  "x24(s8)",
    "x25(s9)",   "x26(s10)", "x27(s11)", "x28(t3)",  "x29(t4)",
    "x30(t5)",   "x31(t6)",
};

const char *kAbiNames[32] = {
    "zero", "ra", "sp", "gp", "tp", "t0", "t1", "t2",
    "s0",   "s1", "a0", "a1", "a2", "a3", "a4", "a5",
    "a6",   "a7", "s2", "s3", "s4", "s5", "s6", "s7",
    "s8",   "s9", "s10", "s11", "t3", "t4", "t5", "t6",
};

uint32_t bits(uint32_t value, int hi, int lo) {
  return (value >> lo) & ((1u << (hi - lo + 1)) - 1);
}

int32_t sext(uint32_t value, int width) {
  return (int32_t)(value << (32 - width)) >> (32 - width);
}

std::string fmt_reg(int idx) { return kAbiNames[idx]; }

std::string fmt_hex_u32(uint32_t v) {
  char buf[32];
  snprintf(buf, sizeof(buf), "0x%08x", v);
  return buf;
}

const char *csr_name(uint32_t csr) {
  switch (csr) {
  case 0x300:
    return "mstatus";
  case 0x305:
    return "mtvec";
  case 0x341:
    return "mepc";
  case 0x342:
    return "mcause";
  default:
    return nullptr;
  }
}

std::string fmt_csr(uint32_t csr) {
  const char *name = csr_name(csr);
  if (name != nullptr) {
    return name;
  }
  char buf[32];
  snprintf(buf, sizeof(buf), "0x%03x", csr);
  return buf;
}

std::string disassemble_inst(vaddr_t pc, uint32_t inst) {
  uint32_t opcode = bits(inst, 6, 0);
  uint32_t rd = bits(inst, 11, 7);
  uint32_t funct3 = bits(inst, 14, 12);
  uint32_t rs1 = bits(inst, 19, 15);
  uint32_t rs2 = bits(inst, 24, 20);
  uint32_t funct7 = bits(inst, 31, 25);

  auto i_imm = [&]() -> int32_t { return sext(bits(inst, 31, 20), 12); };
  auto s_imm = [&]() -> int32_t {
    return sext((bits(inst, 31, 25) << 5) | bits(inst, 11, 7), 12);
  };
  auto b_imm = [&]() -> int32_t {
    uint32_t imm = (bits(inst, 31, 31) << 12) | (bits(inst, 7, 7) << 11) |
                   (bits(inst, 30, 25) << 5) | (bits(inst, 11, 8) << 1);
    return sext(imm, 13);
  };
  auto u_imm = [&]() -> uint32_t { return inst & 0xfffff000u; };
  auto j_imm = [&]() -> int32_t {
    uint32_t imm = (bits(inst, 31, 31) << 20) | (bits(inst, 19, 12) << 12) |
                   (bits(inst, 20, 20) << 11) | (bits(inst, 30, 21) << 1);
    return sext(imm, 21);
  };

  char buf[128];
  switch (opcode) {
  case 0x33:
    if (funct7 == 0x00 && funct3 == 0x0)
      snprintf(buf, sizeof(buf), "add %s, %s, %s", fmt_reg(rd).c_str(),
               fmt_reg(rs1).c_str(), fmt_reg(rs2).c_str());
    else if (funct7 == 0x20 && funct3 == 0x0)
      snprintf(buf, sizeof(buf), "sub %s, %s, %s", fmt_reg(rd).c_str(),
               fmt_reg(rs1).c_str(), fmt_reg(rs2).c_str());
    else if (funct7 == 0x00 && funct3 == 0x1)
      snprintf(buf, sizeof(buf), "sll %s, %s, %s", fmt_reg(rd).c_str(),
               fmt_reg(rs1).c_str(), fmt_reg(rs2).c_str());
    else if (funct7 == 0x00 && funct3 == 0x2)
      snprintf(buf, sizeof(buf), "slt %s, %s, %s", fmt_reg(rd).c_str(),
               fmt_reg(rs1).c_str(), fmt_reg(rs2).c_str());
    else if (funct7 == 0x00 && funct3 == 0x3)
      snprintf(buf, sizeof(buf), "sltu %s, %s, %s", fmt_reg(rd).c_str(),
               fmt_reg(rs1).c_str(), fmt_reg(rs2).c_str());
    else if (funct7 == 0x00 && funct3 == 0x4)
      snprintf(buf, sizeof(buf), "xor %s, %s, %s", fmt_reg(rd).c_str(),
               fmt_reg(rs1).c_str(), fmt_reg(rs2).c_str());
    else if (funct7 == 0x00 && funct3 == 0x5)
      snprintf(buf, sizeof(buf), "srl %s, %s, %s", fmt_reg(rd).c_str(),
               fmt_reg(rs1).c_str(), fmt_reg(rs2).c_str());
    else if (funct7 == 0x20 && funct3 == 0x5)
      snprintf(buf, sizeof(buf), "sra %s, %s, %s", fmt_reg(rd).c_str(),
               fmt_reg(rs1).c_str(), fmt_reg(rs2).c_str());
    else if (funct7 == 0x00 && funct3 == 0x6)
      snprintf(buf, sizeof(buf), "or %s, %s, %s", fmt_reg(rd).c_str(),
               fmt_reg(rs1).c_str(), fmt_reg(rs2).c_str());
    else if (funct7 == 0x00 && funct3 == 0x7)
      snprintf(buf, sizeof(buf), "and %s, %s, %s", fmt_reg(rd).c_str(),
               fmt_reg(rs1).c_str(), fmt_reg(rs2).c_str());
    else if (funct7 == 0x01 && funct3 == 0x0)
      snprintf(buf, sizeof(buf), "mul %s, %s, %s", fmt_reg(rd).c_str(),
               fmt_reg(rs1).c_str(), fmt_reg(rs2).c_str());
    else if (funct7 == 0x01 && funct3 == 0x1)
      snprintf(buf, sizeof(buf), "mulh %s, %s, %s", fmt_reg(rd).c_str(),
               fmt_reg(rs1).c_str(), fmt_reg(rs2).c_str());
    else if (funct7 == 0x01 && funct3 == 0x2)
      snprintf(buf, sizeof(buf), "mulhsu %s, %s, %s", fmt_reg(rd).c_str(),
               fmt_reg(rs1).c_str(), fmt_reg(rs2).c_str());
    else if (funct7 == 0x01 && funct3 == 0x3)
      snprintf(buf, sizeof(buf), "mulhu %s, %s, %s", fmt_reg(rd).c_str(),
               fmt_reg(rs1).c_str(), fmt_reg(rs2).c_str());
    else if (funct7 == 0x01 && funct3 == 0x4)
      snprintf(buf, sizeof(buf), "div %s, %s, %s", fmt_reg(rd).c_str(),
               fmt_reg(rs1).c_str(), fmt_reg(rs2).c_str());
    else if (funct7 == 0x01 && funct3 == 0x5)
      snprintf(buf, sizeof(buf), "divu %s, %s, %s", fmt_reg(rd).c_str(),
               fmt_reg(rs1).c_str(), fmt_reg(rs2).c_str());
    else if (funct7 == 0x01 && funct3 == 0x6)
      snprintf(buf, sizeof(buf), "rem %s, %s, %s", fmt_reg(rd).c_str(),
               fmt_reg(rs1).c_str(), fmt_reg(rs2).c_str());
    else if (funct7 == 0x01 && funct3 == 0x7)
      snprintf(buf, sizeof(buf), "remu %s, %s, %s", fmt_reg(rd).c_str(),
               fmt_reg(rs1).c_str(), fmt_reg(rs2).c_str());
    else
      snprintf(buf, sizeof(buf), "unknown-r  %s", fmt_hex_u32(inst).c_str());
    return buf;
  case 0x13:
    if (funct3 == 0x0)
      snprintf(buf, sizeof(buf), "addi %s, %s, %d", fmt_reg(rd).c_str(),
               fmt_reg(rs1).c_str(), i_imm());
    else if (funct3 == 0x2)
      snprintf(buf, sizeof(buf), "slti %s, %s, %d", fmt_reg(rd).c_str(),
               fmt_reg(rs1).c_str(), i_imm());
    else if (funct3 == 0x3)
      snprintf(buf, sizeof(buf), "sltiu %s, %s, %d", fmt_reg(rd).c_str(),
               fmt_reg(rs1).c_str(), i_imm());
    else if (funct3 == 0x4)
      snprintf(buf, sizeof(buf), "xori %s, %s, %d", fmt_reg(rd).c_str(),
               fmt_reg(rs1).c_str(), i_imm());
    else if (funct3 == 0x6)
      snprintf(buf, sizeof(buf), "ori %s, %s, %d", fmt_reg(rd).c_str(),
               fmt_reg(rs1).c_str(), i_imm());
    else if (funct3 == 0x7)
      snprintf(buf, sizeof(buf), "andi %s, %s, %d", fmt_reg(rd).c_str(),
               fmt_reg(rs1).c_str(), i_imm());
    else if (funct3 == 0x1)
      snprintf(buf, sizeof(buf), "slli %s, %s, %u", fmt_reg(rd).c_str(),
               fmt_reg(rs1).c_str(), bits(inst, 24, 20));
    else if (funct3 == 0x5 && funct7 == 0x00)
      snprintf(buf, sizeof(buf), "srli %s, %s, %u", fmt_reg(rd).c_str(),
               fmt_reg(rs1).c_str(), bits(inst, 24, 20));
    else if (funct3 == 0x5 && funct7 == 0x20)
      snprintf(buf, sizeof(buf), "srai %s, %s, %u", fmt_reg(rd).c_str(),
               fmt_reg(rs1).c_str(), bits(inst, 24, 20));
    else
      snprintf(buf, sizeof(buf), "unknown-i  %s", fmt_hex_u32(inst).c_str());
    return buf;
  case 0x03: {
    const char *mn = funct3 == 0x0 ? "lb" : funct3 == 0x1 ? "lh" : funct3 == 0x2 ? "lw" : funct3 == 0x4 ? "lbu" : funct3 == 0x5 ? "lhu" : "unknown-load";
    snprintf(buf, sizeof(buf), "%s %s, %d(%s)", mn, fmt_reg(rd).c_str(),
             i_imm(), fmt_reg(rs1).c_str());
    return buf;
  }
  case 0x23: {
    const char *mn = funct3 == 0x0 ? "sb" : funct3 == 0x1 ? "sh" : funct3 == 0x2 ? "sw" : "unknown-store";
    snprintf(buf, sizeof(buf), "%s %s, %d(%s)", mn, fmt_reg(rs2).c_str(),
             s_imm(), fmt_reg(rs1).c_str());
    return buf;
  }
  case 0x63: {
    const char *mn = funct3 == 0x0 ? "beq" : funct3 == 0x1 ? "bne" : funct3 == 0x4 ? "blt" : funct3 == 0x5 ? "bge" : funct3 == 0x6 ? "bltu" : funct3 == 0x7 ? "bgeu" : "unknown-branch";
    snprintf(buf, sizeof(buf), "%s %s, %s, %s", mn, fmt_reg(rs1).c_str(),
             fmt_reg(rs2).c_str(), fmt_hex_u32((uint32_t)(pc + b_imm())).c_str());
    return buf;
  }
  case 0x37:
    snprintf(buf, sizeof(buf), "lui %s, %s", fmt_reg(rd).c_str(),
             fmt_hex_u32(u_imm()).c_str());
    return buf;
  case 0x17:
    snprintf(buf, sizeof(buf), "auipc %s, %s", fmt_reg(rd).c_str(),
             fmt_hex_u32(u_imm()).c_str());
    return buf;
  case 0x6f:
    snprintf(buf, sizeof(buf), "jal %s, %s", fmt_reg(rd).c_str(),
             fmt_hex_u32((uint32_t)(pc + j_imm())).c_str());
    return buf;
  case 0x67:
    snprintf(buf, sizeof(buf), "jalr %s, %d(%s)", fmt_reg(rd).c_str(),
             i_imm(), fmt_reg(rs1).c_str());
    return buf;
  case 0x73:
    if (inst == 0x00000073)
      return "ecall";
    if (inst == 0x00100073)
      return "ebreak";
    if (inst == 0x30200073)
      return "mret";
    if (funct3 == 0x1)
      snprintf(buf, sizeof(buf), "csrrw %s, %s, %s", fmt_reg(rd).c_str(),
               fmt_csr(bits(inst, 31, 20)).c_str(), fmt_reg(rs1).c_str());
    else if (funct3 == 0x2)
      snprintf(buf, sizeof(buf), "csrrs %s, %s, %s", fmt_reg(rd).c_str(),
               fmt_csr(bits(inst, 31, 20)).c_str(), fmt_reg(rs1).c_str());
    else
      snprintf(buf, sizeof(buf), "system %s", fmt_hex_u32(inst).c_str());
    return buf;
  default:
    snprintf(buf, sizeof(buf), "unknown %s", fmt_hex_u32(inst).c_str());
    return buf;
  }
}

void *load_sym(const char *name) {
  void *sym = dlsym(handle, name);
  Assert(sym != nullptr, "Can not find symbol '%s': %s", name, dlerror());
  return sym;
}

void print_report_header(const char *title) {
  _Log("\n");
  _Log(ANSI_FMT("========== %s ==========" , ANSI_FG_RED) "\n", title);
}

void print_retired_inst_context() {
  if (retired_inst == nullptr) {
    _Log("  retired inst : <none>\n");
    return;
  }
  _Log("  inst_id      : %lu\n", retired_inst->inst_id);
  _Log("  dut pc       : " FMT_WORD "\n", retired_inst->pc);
  _Log("  dut inst     : " FMT_WORD "\n", retired_inst->inst);
  _Log("  dut asm      : %s\n",
       disassemble_inst(retired_inst->pc, retired_inst->inst).c_str());
}

void report_pc_align_failure(int align_steps) {
  print_report_header("DIFFTEST PC ALIGN FAILURE");
  print_retired_inst_context();
  _Log("  ref pc       : " FMT_WORD "\n", ref_regs.pc);
  _Log("  align steps  : %d (max 8)\n", align_steps);
  _Log(ANSI_FMT("====================================\n", ANSI_FG_RED));
}

void report_gpr_mismatch(int idx, word_t dut, word_t ref) {
  print_report_header("DIFFTEST REGISTER MISMATCH");
  print_retired_inst_context();
  _Log("  ref next pc  : " FMT_WORD "\n", ref_regs.pc);
  _Log("  bad reg      : %s\n", kGprNames[idx]);
  _Log("  ref value    : " FMT_WORD "\n", ref);
  _Log("  dut value    : " FMT_WORD "\n", dut);
  _Log("  delta(xor)   : " FMT_WORD "\n", ref ^ dut);
  _Log(ANSI_FMT("====================================\n", ANSI_FG_RED));
}

bool compare_gprs() {
  for (int i = 0; i < 32; i++) {
    word_t dut = cpu_get_gpr(i);
    if (dut != ref_regs.gpr[i]) {
      report_gpr_mismatch(i, dut, ref_regs.gpr[i]);
      return false;
    }
  }
  return true;
}

} // namespace

void init_difftest(const char *diff_so_file) {
  Assert(diff_so_file != nullptr,
         "CONFIG_DIFFTEST is on but no --diff=REF_SO is given");

  handle = dlopen(diff_so_file, RTLD_LAZY);
  Assert(handle != nullptr, "Can not open '%s': %s", diff_so_file, dlerror());

  ref_difftest_memcpy = (difftest_memcpy_t)load_sym("difftest_memcpy");
  ref_difftest_regcpy = (difftest_regcpy_t)load_sym("difftest_regcpy");
  ref_difftest_exec = (difftest_exec_t)load_sym("difftest_exec");
  ref_difftest_raise_intr =
      (difftest_raise_intr_t)load_sym("difftest_raise_intr");
  ref_difftest_init = (difftest_init_t)load_sym("difftest_init");

  ref_difftest_init(0);
  if (rom_img_size > 0) {
    ref_difftest_memcpy(ROM_OFFSET, rom, rom_img_size, DIFFTEST_TO_REF);
  }
  Log("Difftest reference loaded from %s", diff_so_file);
}

void difftest_step() {
  if (retired_inst == nullptr || ref_difftest_regcpy == nullptr) {
    return;
  }

  ref_difftest_regcpy(&ref_regs, DIFFTEST_TO_DUT);
  int align_steps = 0;
  while (ref_regs.pc != retired_inst->pc && align_steps < 8) {
    ref_difftest_exec(1);
    ref_difftest_regcpy(&ref_regs, DIFFTEST_TO_DUT);
    align_steps++;
  }
  if (ref_regs.pc != retired_inst->pc) {
    report_pc_align_failure(align_steps);
    set_engine_state(ENGINE_ABORT, retired_inst->pc, 1);
    return;
  }

  ref_difftest_exec(1);
  ref_difftest_regcpy(&ref_regs, DIFFTEST_TO_DUT);

  if (!compare_gprs()) {
    set_engine_state(ENGINE_ABORT, retired_inst->pc, 1);
  }
}

void close_difftest() {
  if (handle != nullptr) {
    dlclose(handle);
    handle = nullptr;
  }
  ref_difftest_memcpy = nullptr;
  ref_difftest_regcpy = nullptr;
  ref_difftest_exec = nullptr;
  ref_difftest_raise_intr = nullptr;
  ref_difftest_init = nullptr;
}