/*
 * SPDX-FileCopyrightText: 2026 ECOS Team <ecos-all@ict.ac.cn>
 *
 * SPDX-License-Identifier: MulanPSL-2.0
 */

#ifndef RVISS_RISCV64_DECODE_H
#define RVISS_RISCV64_DECODE_H

#include "exec_types.h"
#include "operand_types.h"

/* Decode and dispatch share the union. Each handler gets its own member. */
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

/* A false result marks a reserved encoding. Do not try other entries. */
typedef bool (*DHelper)(uint32_t instr, ExecOperands *operands);

typedef struct {
  EHelper exec;
  ExecOperands operands;
} Decode;

/* INSTR(name, pattern, decode, exec) pairs two reusable functions. */
typedef struct {
  const char *name;
  const char *pattern;
  uint32_t key, mask;
  DHelper decode; /* NONE maps to NULL: no operands to extract. */
  EHelper exec;
} InstrEntry;

void riscv_decode_init(void);
/* Decode a raw 16- or 32-bit instruction. False means illegal instruction. */
bool riscv_decode(uint32_t instr, Decode *s);

#endif /* RVISS_RISCV64_DECODE_H */
