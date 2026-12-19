/*
 * SPDX-FileCopyrightText: 2026 ECOS Team <ecos-all@ict.ac.cn>
 *
 * SPDX-License-Identifier: MulanPSL-2.0
 */

#ifndef RVISS_RISCV64_FP_OPERANDS_H
#define RVISS_RISCV64_FP_OPERANDS_H

#include "encoding.h"
#include "operand_types.h"

static inline bool decode_FP_LOAD(uint32_t i, FpLoadOperands *op) {
  *op = (FpLoadOperands){.fd = RD(i), .rs1 = RS1(i), .imm = IMM_I(i)};
  return true;
}

static inline bool decode_FP_STORE(uint32_t i, FpStoreOperands *op) {
  *op = (FpStoreOperands){.rs1 = RS1(i), .fs2 = RS2(i), .imm = IMM_S(i)};
  return true;
}

static inline bool decode_FP_BINARY(uint32_t i, FpBinaryOperands *op) {
  *op = (FpBinaryOperands){
      .fd = RD(i), .fs1 = RS1(i), .fs2 = RS2(i), .rm = FUNCT3(i)};
  return true;
}

static inline bool decode_FP_UNARY(uint32_t i, FpUnaryOperands *op) {
  *op = (FpUnaryOperands){.fd = RD(i), .fs1 = RS1(i), .rm = FUNCT3(i)};
  return true;
}

static inline bool decode_FP_FMA(uint32_t i, FpFmaOperands *op) {
  *op = (FpFmaOperands){.fd = RD(i),
                        .fs1 = RS1(i),
                        .fs2 = RS2(i),
                        .fs3 = RS3(i),
                        .rm = FUNCT3(i)};
  return true;
}

static inline bool decode_FP_PAIR(uint32_t i, FpPairOperands *op) {
  *op = (FpPairOperands){.fd = RD(i), .fs1 = RS1(i), .fs2 = RS2(i)};
  return true;
}

static inline bool decode_FP_COMPARE(uint32_t i, FpCompareOperands *op) {
  *op = (FpCompareOperands){.rd = RD(i), .fs1 = RS1(i), .fs2 = RS2(i)};
  return true;
}

static inline bool decode_FP_TO_INT(uint32_t i, FpToIntOperands *op) {
  *op = (FpToIntOperands){.rd = RD(i), .fs1 = RS1(i), .rm = FUNCT3(i)};
  return true;
}

static inline bool decode_INT_TO_FP(uint32_t i, IntToFpOperands *op) {
  *op = (IntToFpOperands){.fd = RD(i), .rs1 = RS1(i), .rm = FUNCT3(i)};
  return true;
}

static inline bool decode_FP_TO_GPR(uint32_t i, FpToGprOperands *op) {
  *op = (FpToGprOperands){.rd = RD(i), .fs1 = RS1(i)};
  return true;
}

static inline bool decode_GPR_TO_FP(uint32_t i, GprToFpOperands *op) {
  *op = (GprToFpOperands){.fd = RD(i), .rs1 = RS1(i)};
  return true;
}

static inline bool decode_FP_IMM(uint32_t i, FpImmOperands *op) {
  *op = (FpImmOperands){.fd = RD(i), .index = RS1(i)};
  return true;
}

#endif /* RVISS_RISCV64_FP_OPERANDS_H */
