#include "isa.h"
#include "cpu.h"
#include "engine.h"
#include "memory.h"
#include "common/macro.h"
#include <stdint.h>

#define R(i) (cpu.gpr[(i)])
#define Mr vaddr_read
#define Mw vaddr_write
#define CSRs(gr) (cpu.csr[checkCSR(gr)])

#define NEMUTRAP(thispc, code) set_nemu_state(ENGINE_END, thispc, code)
#define INV(thispc) invalid_inst(thispc)

#define INSTPAT_INST(s) ((s)->isa.inst)
#define INSTPAT_MATCH(s, name, type, ...)                                     \
  {                                                                            \
    int rd = 0;                                                                 \
    word_t src1 = 0, src2 = 0, imm = 0;                                         \
    decode_operand(s, &rd, &src1, &src2, &imm, concat(TYPE_, type));            \
    __VA_ARGS__;                                                                \
  }

typedef enum { TYPE_I, TYPE_U, TYPE_S, TYPE_J, TYPE_B, TYPE_R, TYPE_N } op_type_t;

static inline void pattern_decode(const char *str, int len, uint64_t *key,
                                  uint64_t *mask, uint64_t *shift) {
  uint64_t __key = 0, __mask = 0, __shift = 0;
#define macro(i)                                                                \
  if ((i) >= len)                                                               \
    goto finish;                                                                \
  else {                                                                        \
    char c = str[i];                                                            \
    if (c != ' ') {                                                             \
      Assert(c == '0' || c == '1' || c == '?',                                 \
             "invalid character '%c' in pattern string", c);                   \
      __key = (__key << 1) | (c == '1' ? 1 : 0);                               \
      __mask = (__mask << 1) | (c == '?' ? 0 : 1);                             \
      __shift = (c == '?' ? __shift + 1 : 0);                                  \
    }                                                                           \
  }
#define macro2(i) macro(i); macro((i) + 1)
#define macro4(i) macro2(i); macro2((i) + 2)
#define macro8(i) macro4(i); macro4((i) + 4)
#define macro16(i) macro8(i); macro8((i) + 8)
#define macro32(i) macro16(i); macro16((i) + 16)
#define macro64(i) macro32(i); macro32((i) + 32)
  macro64(0);
  panic("pattern too long");
#undef macro
finish:
  *key = __key >> __shift;
  *mask = __mask >> __shift;
  *shift = __shift;
}

#define INSTPAT(pattern, ...)                                                   \
  do {                                                                          \
    uint64_t key, mask, shift;                                                  \
    pattern_decode(pattern, STRLEN(pattern), &key, &mask, &shift);              \
    if ((((uint64_t)INSTPAT_INST(s) >> shift) & mask) == key) {                 \
      INSTPAT_MATCH(s, ##__VA_ARGS__);                                          \
      goto instpat_end;                                                         \
    }                                                                           \
  } while (0)

#define INSTPAT_START() do {
#define INSTPAT_END()   } while (0); instpat_end: ;

static inline uint32_t inst_fetch(vaddr_t *pc, int len) {
  uint32_t inst = vaddr_ifetch(*pc, len);
  *pc += len;
  return inst;
}

static inline int check_reg_idx(int idx) {
  Assert(idx >= 0 && idx < 32, "bad reg idx %d", idx);
  return idx;
}

static inline word_t isa_raise_intr_impl(word_t NO, vaddr_t epc) {
  word_t mstatus = cpu.csr[CSR_MSTATUS];
  word_t old_mie = (mstatus >> 3) & 1;
  if (old_mie) {
    mstatus |= (1 << 7);
  } else {
    mstatus &= ~(1 << 7);
  }
  mstatus &= ~(1 << 3);
  mstatus = (mstatus & ~(3 << 11)) | (3 << 11);
  cpu.csr[CSR_MSTATUS] = mstatus;
  cpu.csr[CSR_MEPC] = epc;
  cpu.csr[CSR_MCAUSE] = NO;
  return cpu.csr[CSR_MTVEC];
}

vaddr_t isa_raise_intr(word_t NO, vaddr_t epc) { return isa_raise_intr_impl(NO, epc); }

void init_isa(void) {
  cpu.pc = ROM_BASE;
  cpu.gpr[0] = 0;
  if (cpu.csr[CSR_MSTATUS] == 0) {
    cpu.csr[CSR_MSTATUS] = 0x1800;
  }
}

static inline void decode_operand(Decode *s, int *rd, word_t *src1, word_t *src2,
                                  word_t *imm, int type) {
  uint32_t i = s->isa.inst;
  int rs1 = check_reg_idx(BITS(i, 19, 15));
  int rs2 = check_reg_idx(BITS(i, 24, 20));
  *rd = check_reg_idx(BITS(i, 11, 7));
  switch (type) {
  case TYPE_I:
    *src1 = R(rs1);
    *imm = SEXT(BITS(i, 31, 20), 12);
    break;
  case TYPE_U:
    *imm = SEXT(BITS(i, 31, 12), 20) << 12;
    break;
  case TYPE_S:
    *src1 = R(rs1);
    *src2 = R(rs2);
    *imm = (SEXT(BITS(i, 31, 25), 7) << 5) | BITS(i, 11, 7);
    break;
  case TYPE_B:
    *src1 = R(rs1);
    *src2 = R(rs2);
    *imm = SEXT((BITS(i, 31, 31) << 12) | (BITS(i, 7, 7) << 11) |
                    (BITS(i, 30, 25) << 5) | (BITS(i, 11, 8) << 1),
                13);
    break;
  case TYPE_R:
    *src1 = R(rs1);
    *src2 = R(rs2);
    break;
  case TYPE_J:
    *imm = SEXT((BITS(i, 31, 31) << 20) | (BITS(i, 19, 12) << 12) |
                    (BITS(i, 20, 20) << 11) | (BITS(i, 30, 21) << 1),
                21);
    break;
  case TYPE_N:
    break;
  default:
    panic("unsupported type = %d", type);
  }
}

static int decode_exec(Decode *s) {
  s->dnpc = s->snpc;

  INSTPAT_START();
  INSTPAT("??????? ????? ????? ??? ????? 00101 11", auipc, U, R(rd) = s->pc + imm);
  INSTPAT("??????? ????? ????? ??? ????? 01101 11", lui, U, R(rd) = imm);
  INSTPAT("0000000 ????? ????? 000 ????? 01100 11", add, R, R(rd) = src1 + src2);
  INSTPAT("0100000 ????? ????? 000 ????? 01100 11", sub, R, R(rd) = src1 - src2);
  INSTPAT("0000000 ????? ????? 001 ????? 01100 11", sll, R, R(rd) = (uint32_t)src1 << (src2 & 0x1F));
  INSTPAT("0000000 ????? ????? 010 ????? 01100 11", slt, R, R(rd) = (int32_t)src1 < (int32_t)src2 ? 1 : 0);
  INSTPAT("0000000 ????? ????? 011 ????? 01100 11", sltu, R, R(rd) = (uint32_t)src1 < (uint32_t)src2 ? 1 : 0);
  INSTPAT("0000000 ????? ????? 100 ????? 01100 11", xor, R, R(rd) = src1 ^ src2);
  INSTPAT("0000000 ????? ????? 101 ????? 01100 11", srl, R, R(rd) = (uint32_t)src1 >> (src2 & 0x1F));
  INSTPAT("0100000 ????? ????? 101 ????? 01100 11", sra, R, R(rd) = (int32_t)src1 >> (src2 & 0x1F));
  INSTPAT("0000000 ????? ????? 110 ????? 01100 11", or, R, R(rd) = src1 | src2);
  INSTPAT("0000000 ????? ????? 111 ????? 01100 11", and, R, R(rd) = src1 & src2);
  INSTPAT("0000001 ????? ????? 000 ????? 01100 11", mul, R, R(rd) = src1 * src2);
  INSTPAT("0000001 ????? ????? 001 ????? 01100 11", mulh, R, { int64_t res = (int64_t)(int32_t)src1 * (int64_t)(int32_t)src2; R(rd) = (uint32_t)(res >> 32); });
  INSTPAT("0000001 ????? ????? 010 ????? 01100 11", mulhsu, R, { uint64_t res = (int64_t)(int32_t)src1 * (uint64_t)(uint32_t)src2; R(rd) = (uint32_t)(res >> 32); });
  INSTPAT("0000001 ????? ????? 011 ????? 01100 11", mulhu, R, { uint64_t res = (uint64_t)(uint32_t)src1 * (uint64_t)(uint32_t)src2; R(rd) = (uint32_t)(res >> 32); });
  INSTPAT("0000001 ????? ????? 100 ????? 01100 11", div, R, { int32_t a = (int32_t)src1, b = (int32_t)src2; R(rd) = (b == 0) ? 0xffffffffu : (a == (int32_t)0x80000000 && b == -1) ? (uint32_t)a : (uint32_t)(a / b); });
  INSTPAT("0000001 ????? ????? 101 ????? 01100 11", divu, R, { uint32_t a = (uint32_t)src1, b = (uint32_t)src2; R(rd) = (b == 0) ? 0xffffffffu : (a / b); });
  INSTPAT("0000001 ????? ????? 110 ????? 01100 11", rem, R, { int32_t a = (int32_t)src1, b = (int32_t)src2; R(rd) = (b == 0) ? (uint32_t)a : (a == (int32_t)0x80000000 && b == -1) ? 0 : (uint32_t)(a % b); });
  INSTPAT("0000001 ????? ????? 111 ????? 01100 11", remu, R, { uint32_t a = (uint32_t)src1, b = (uint32_t)src2; R(rd) = (b == 0) ? a : (a % b); });
  INSTPAT("??????? ????? ????? 000 ????? 11000 11", beq, B, if (src1 == src2) s->dnpc = s->pc + imm);
  INSTPAT("??????? ????? ????? 001 ????? 11000 11", bne, B, if (src1 != src2) s->dnpc = s->pc + imm);
  INSTPAT("??????? ????? ????? 100 ????? 11000 11", blt, B, if ((int32_t)src1 < (int32_t)src2) s->dnpc = s->pc + imm);
  INSTPAT("??????? ????? ????? 101 ????? 11000 11", bge, B, if ((int32_t)src1 >= (int32_t)src2) s->dnpc = s->pc + imm);
  INSTPAT("??????? ????? ????? 110 ????? 11000 11", bltu, B, if ((uint32_t)src1 < (uint32_t)src2) s->dnpc = s->pc + imm);
  INSTPAT("??????? ????? ????? 111 ????? 11000 11", bgeu, B, if ((uint32_t)src1 >= (uint32_t)src2) s->dnpc = s->pc + imm);
  INSTPAT("??????? ????? ????? ??? ????? 11011 11", jal, J, R(rd) = s->pc + 4; s->dnpc = s->pc + imm);
  INSTPAT("??????? ????? ????? 100 ????? 00000 11", lbu, I, R(rd) = Mr(src1 + imm, 1));
  INSTPAT("??????? ????? ????? 000 ????? 11001 11", jalr, I, R(rd) = s->pc + 4; s->dnpc = (imm + src1) & ~1u);
  INSTPAT("??????? ????? ????? 000 ????? 00000 11", lb, I, R(rd) = SEXT(Mr(src1 + imm, 1), 8));
  INSTPAT("??????? ????? ????? 001 ????? 00000 11", lh, I, R(rd) = SEXT(Mr(src1 + imm, 2), 16));
  INSTPAT("??????? ????? ????? 010 ????? 00000 11", lw, I, R(rd) = Mr(src1 + imm, 4));
  INSTPAT("??????? ????? ????? 101 ????? 00000 11", lhu, I, R(rd) = Mr(src1 + imm, 2) & 0xffffu);
  INSTPAT("??????? ????? ????? 000 ????? 00100 11", addi, I, R(rd) = src1 + imm);
  INSTPAT("??????? ????? ????? 010 ????? 00100 11", slti, I, R(rd) = ((int32_t)src1 < (int32_t)imm) ? 1 : 0);
  INSTPAT("??????? ????? ????? 011 ????? 00100 11", sltiu, I, R(rd) = ((uint32_t)src1 < (uint32_t)imm) ? 1 : 0);
  INSTPAT("??????? ????? ????? 100 ????? 00100 11", xori, I, R(rd) = src1 ^ imm);
  INSTPAT("??????? ????? ????? 110 ????? 00100 11", ori, I, R(rd) = src1 | imm);
  INSTPAT("??????? ????? ????? 111 ????? 00100 11", andi, I, R(rd) = src1 & imm);
  INSTPAT("0000000 ????? ????? 001 ????? 00100 11", slli, I, R(rd) = src1 << (imm & 0x1f));
  INSTPAT("0000000 ????? ????? 101 ????? 00100 11", srli, I, R(rd) = (uint32_t)src1 >> (imm & 0x1f));
  INSTPAT("0100000 ????? ????? 101 ????? 00100 11", srai, I, R(rd) = (int32_t)src1 >> (imm & 0x1f));
  INSTPAT("??????? ????? ????? 000 ????? 01000 11", sb, S, Mw(src1 + imm, 1, src2));
  INSTPAT("??????? ????? ????? 001 ????? 01000 11", sh, S, Mw(src1 + imm, 2, src2));
  INSTPAT("??????? ????? ????? 010 ????? 01000 11", sw, S, Mw(src1 + imm, 4, src2));
  INSTPAT("??????? ????? ????? 010 ????? 11100 11", csrrs, I, { word_t t = CSRs(imm); CSRs(imm) = t | src1; R(rd) = t; });
  INSTPAT("??????? ????? ????? 001 ????? 11100 11", csrrw, I, { word_t t = CSRs(imm); CSRs(imm) = src1; R(rd) = t; });
  INSTPAT("0000000 00000 00000 000 00000 11100 11", ecall, N, s->dnpc = isa_raise_intr(11, s->pc));
  INSTPAT("0011000 00010 00000 000 00000 11100 11", mret, R, { word_t mstatus = cpu.csr[CSR_MSTATUS]; mstatus |= (1 << 7); mstatus &= ~(1 << 3); mstatus &= ~(3 << 11); cpu.csr[CSR_MSTATUS] = mstatus; s->dnpc = cpu.csr[CSR_MEPC]; });
  INSTPAT("0000000 00001 00000 000 00000 11100 11", ebreak, N, NEMUTRAP(s->pc, R(10)));
  INSTPAT("??????? ????? ????? ??? ????? ????? ??", inv, N, INV(s->pc));
  INSTPAT_END();

  R(0) = 0;
  return 0;
}

int isa_exec_once(Decode *s) {
  s->isa.inst = inst_fetch(&s->snpc, 4);
  return decode_exec(s);
}
