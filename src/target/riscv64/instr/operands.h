/*
 * SPDX-FileCopyrightText: 2026 ECOS Team <ecos-all@ict.ac.cn>
 *
 * SPDX-License-Identifier: MulanPSL-2.0
 */

#ifndef RVISS_RISCV64_INSTR_OPERANDS_H
#define RVISS_RISCV64_INSTR_OPERANDS_H

#include "encoding.h"
#include "operand_types.h"

static inline bool decode_RD_ONLY(uint32_t i, RdOperands *op) {
  op->rd = RD(i);
  return true;
}

static inline bool decode_BASE(uint32_t i, BaseOperands *op) {
  op->rs1 = RS1(i);
  return true;
}

static inline bool decode_R(uint32_t i, ROperands *op) {
  *op = (ROperands){.rd = RD(i), .rs1 = RS1(i), .rs2 = RS2(i)};
  return true;
}

static inline bool decode_I(uint32_t i, IOperands *op) {
  *op = (IOperands){.rd = RD(i), .rs1 = RS1(i), .imm = IMM_I(i)};
  return true;
}

static inline bool decode_S(uint32_t i, SOperands *op) {
  *op = (SOperands){.rs1 = RS1(i), .rs2 = RS2(i), .imm = IMM_S(i)};
  return true;
}

static inline bool decode_B(uint32_t i, BOperands *op) {
  *op = (BOperands){.rs1 = RS1(i), .rs2 = RS2(i), .offset = IMM_B(i)};
  return true;
}

static inline bool decode_U(uint32_t i, UOperands *op) {
  *op = (UOperands){.rd = RD(i), .imm = IMM_U(i)};
  return true;
}

static inline bool decode_J(uint32_t i, JOperands *op) {
  *op = (JOperands){.rd = RD(i), .offset = IMM_J(i)};
  return true;
}

static inline bool decode_UNARY(uint32_t i, UnaryOperands *op) {
  *op = (UnaryOperands){.rd = RD(i), .rs1 = RS1(i)};
  return true;
}

static inline bool decode_SHIFT(uint32_t i, ShiftOperands *op) {
  *op = (ShiftOperands){.rd = RD(i), .rs1 = RS1(i), .shamt = BITS(i, 25, 20)};
  return true;
}

static inline bool decode_SHIFT_W(uint32_t i, ShiftOperands *op) {
  *op = (ShiftOperands){.rd = RD(i), .rs1 = RS1(i), .shamt = BITS(i, 24, 20)};
  return true;
}

static inline bool decode_BIT_INDEX(uint32_t i, BitIndexOperands *op) {
  *op =
      (BitIndexOperands){.rd = RD(i), .rs1 = RS1(i), .index = BITS(i, 25, 20)};
  return true;
}

static inline bool decode_CSR_REG(uint32_t i, CsrRegOperands *op) {
  *op = (CsrRegOperands){.addr = BITS(i, 31, 20), .rd = RD(i), .rs1 = RS1(i)};
  return true;
}

static inline bool decode_CSR_IMM(uint32_t i, CsrImmOperands *op) {
  *op = (CsrImmOperands){.addr = BITS(i, 31, 20), .rd = RD(i), .uimm = RS1(i)};
  return true;
}

#endif /* RVISS_RISCV64_INSTR_OPERANDS_H */
