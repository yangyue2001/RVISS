/*
 * SPDX-FileCopyrightText: 2026 ECOS Team <ecos-all@ict.ac.cn>
 *
 * SPDX-License-Identifier: MulanPSL-2.0
 */

#ifndef RVISS_CPU_OPERANDS_H
#define RVISS_CPU_OPERANDS_H

#include <common.h>

/* 寄存器字段均为编号。立即数和偏移已经按指令语义扩展到 XLEN。 */
typedef struct {
  uint8_t rd, rs1, rs2;
} ROperands;

typedef struct {
  uint8_t rd, rs1;
  word_t imm;
} IOperands;

typedef struct {
  uint8_t rs1, rs2;
  word_t imm;
} SOperands;

typedef struct {
  uint8_t rs1, rs2;
  word_t offset;
} BOperands;

typedef struct {
  uint8_t rd;
  word_t imm;
} UOperands;

typedef struct {
  uint8_t rd;
  word_t offset;
} JOperands;

typedef struct {
  uint8_t rd, rs1;
} UnaryOperands;

typedef struct {
  uint8_t rd, rs1, shamt;
} ShiftOperands;

typedef struct {
  uint8_t rd, rs1, index;
} BitIndexOperands;

typedef struct {
  uint16_t addr;
  uint8_t rd, rs1;
} CsrRegOperands;

typedef struct {
  uint16_t addr;
  uint8_t rd, uimm;
} CsrImmOperands;

typedef enum {
  kRne = 0,
  kRtz = 1,
  kRdn = 2,
  kRup = 3,
  kRmm = 4,
  kReserved5 = 5,
  kReserved6 = 6,
  kDyn = 7
} FpRoundingMode;

/* fd、fsN 访问 FPR，rd、rsN 访问 GPR。仅显式编码舍入模式的指令携带 rm。 */
typedef struct {
  uint8_t fd, fs1, fs2;
  FpRoundingMode rm;
} FpBinaryOperands;

typedef struct {
  uint8_t fd, fs1;
  FpRoundingMode rm;
} FpUnaryOperands;

typedef struct {
  uint8_t fd, fs1, fs2, fs3;
  FpRoundingMode rm;
} FpFmaOperands;

typedef struct {
  uint8_t fd, fs1, fs2;
} FpPairOperands;

typedef struct {
  uint8_t rd, fs1, fs2;
} FpCompareOperands;

typedef struct {
  uint8_t rd, fs1;
  FpRoundingMode rm;
} FpToIntOperands;

typedef struct {
  uint8_t fd, rs1;
  FpRoundingMode rm;
} IntToFpOperands;

typedef struct {
  uint8_t rd, fs1;
} FpToGprOperands;

typedef struct {
  uint8_t fd, rs1;
} GprToFpOperands;

typedef struct {
  uint8_t fd, index;
} FpImmOperands;

typedef struct {
  uint8_t fd, rs1;
  word_t imm;
} FpLoadOperands;

typedef struct {
  uint8_t rs1, fs2;
  word_t imm;
} FpStoreOperands;

#endif /* RVISS_CPU_OPERANDS_H */
