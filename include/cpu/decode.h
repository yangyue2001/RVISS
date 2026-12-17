/*
 * SPDX-FileCopyrightText: 2026 ECOS Team <ecos-all@ict.ac.cn>
 *
 * SPDX-License-Identifier: MulanPSL-2.0
 */

#ifndef RVISS_CPU_DECODE_H
#define RVISS_CPU_DECODE_H

#include <cpu/exec.h>

/* 联合体只在译码和分派之间传递，执行函数只接收对应成员。 */
typedef union {
  ROperands r;
  IOperands i;
  SOperands s;
  BOperands b;
  UOperands u;
  JOperands j;
  UnaryOperands unary;
  ShiftOperands shift;
  BitIndexOperands bit_index;
  CsrRegOperands csr_reg;
  CsrImmOperands csr_imm;
  FpBinaryOperands fp_binary;
  FpUnaryOperands fp_unary;
  FpFmaOperands fp_fma;
  FpPairOperands fp_pair;
  FpCompareOperands fp_compare;
  FpToIntOperands fp_to_int;
  IntToFpOperands int_to_fp;
  FpToGprOperands fp_to_gpr;
  GprToFpOperands gpr_to_fp;
  FpImmOperands fp_imm;
  FpLoadOperands fp_load;
  FpStoreOperands fp_store;
} ExecOperands;

typedef ExecResult (*EHelper)(ExecContext *ctx, const ExecOperands *operands);

/* 匹配后提取操作数。返回 false 表示保留编码，不再尝试其他表项。 */
typedef bool (*DHelper)(uint32_t instr, ExecOperands *operands);

typedef struct {
  EHelper exec;
  ExecOperands operands;
} Decode;

/* INSTR(name, pattern, decode, exec) 指定两个可独立复用的函数。 */
typedef struct {
  const char *name;
  const char *pattern;
  uint32_t key, mask;
  DHelper decode; /* NONE 对应 NULL，匹配后无需提取操作数 */
  EHelper exec;
} InstrEntry;

void riscv_decode_init(void);
/* 输入取到的 16 或 32 位原码；false 表示非法指令。 */
bool riscv_decode(uint32_t instr, Decode *s);

#endif /* RVISS_CPU_DECODE_H */
