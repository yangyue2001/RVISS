/*
 * SPDX-FileCopyrightText: 2026 ECOS Team <ecos-all@ict.ac.cn>
 *
 * SPDX-License-Identifier: MulanPSL-2.0
 */

#ifndef RVISS_RISCV64_INSTR_C_OPERANDS_H
#define RVISS_RISCV64_INSTR_C_OPERANDS_H

#include "encoding.h"
#include "operand_types.h"
#include <autoconf.h>

/* CR/CI use the usual rd bits. Compact registers map to x8..15 or f8..15. */
static inline unsigned c_rs2(uint32_t i) { return BITS(i, 6, 2); }
static inline unsigned c_rs1p(uint32_t i) { return 8 + BITS(i, 9, 7); }
static inline unsigned c_rs2p(uint32_t i) { return 8 + BITS(i, 4, 2); }
static inline unsigned c_uimm6(uint32_t i) {
  return (BIT(i, 12) << 5) | BITS(i, 6, 2);
}

static inline bool decode_CIW(uint32_t i, IOperands *op) {
  const unsigned imm = (BITS(i, 10, 7) << 6) | (BITS(i, 12, 11) << 4) |
                       (BIT(i, 5) << 3) | (BIT(i, 6) << 2);
  if (!imm)
    return false;
  *op = (IOperands){.rd = c_rs2p(i), .rs1 = 2, .imm = imm};
  return true;
}

static inline bool decode_CI(uint32_t i, IOperands *op) {
  *op = (IOperands){.rd = RD(i), .rs1 = RD(i), .imm = SEXT(c_uimm6(i), 6)};
  return true;
}

static inline bool decode_CI_ADDIW(uint32_t i, IOperands *op) {
  return RD(i) != 0 && decode_CI(i, op);
}

static inline bool decode_CI_LI(uint32_t i, IOperands *op) {
  *op = (IOperands){.rd = RD(i), .rs1 = 0, .imm = SEXT(c_uimm6(i), 6)};
  return true;
}

static inline bool decode_CI_ADDI16SP(uint32_t i, IOperands *op) {
  const unsigned imm = (BIT(i, 12) << 9) | (BITS(i, 4, 3) << 7) |
                       (BIT(i, 5) << 6) | (BIT(i, 2) << 5) | (BIT(i, 6) << 4);
  if (!imm)
    return false;
  *op = (IOperands){.rd = 2, .rs1 = 2, .imm = SEXT(imm, 10)};
  return true;
}

static inline bool decode_CI_LUI(uint32_t i, UOperands *op) {
  const unsigned imm = c_uimm6(i);
  if (!imm)
    return false;
  *op = (UOperands){.rd = RD(i), .imm = SEXT(imm << 12, 18)};
  return true;
}

static inline bool decode_CI_SHIFT(uint32_t i, ShiftOperands *op) {
  *op = (ShiftOperands){.rd = RD(i), .rs1 = RD(i), .shamt = c_uimm6(i)};
  return true;
}

static inline bool decode_CB_SHIFT(uint32_t i, ShiftOperands *op) {
  const unsigned r = c_rs1p(i);
  *op = (ShiftOperands){.rd = r, .rs1 = r, .shamt = c_uimm6(i)};
  return true;
}

static inline bool decode_CB_ANDI(uint32_t i, IOperands *op) {
  const unsigned r = c_rs1p(i);
  *op = (IOperands){.rd = r, .rs1 = r, .imm = SEXT(c_uimm6(i), 6)};
  return true;
}

static inline bool decode_CA(uint32_t i, ROperands *op) {
  const unsigned r = c_rs1p(i);
  *op = (ROperands){.rd = r, .rs1 = r, .rs2 = c_rs2p(i)};
  return true;
}

static inline bool decode_CR_ADD(uint32_t i, ROperands *op) {
  *op = (ROperands){.rd = RD(i), .rs1 = RD(i), .rs2 = c_rs2(i)};
  return true;
}

static inline bool decode_CR_MV(uint32_t i, ROperands *op) {
  *op = (ROperands){.rd = RD(i), .rs1 = 0, .rs2 = c_rs2(i)};
  return true;
}

static inline bool decode_CR_JUMP(uint32_t i, IOperands *op) {
  if (RD(i) == 0)
    return false;
  /* C.JR discards the link. C.JALR writes it to x1. */
  *op = (IOperands){.rd = BIT(i, 12), .rs1 = RD(i), .imm = 0};
  return true;
}

static inline bool decode_CJ(uint32_t i, JOperands *op) {
  const unsigned imm = (BIT(i, 12) << 11) | (BIT(i, 8) << 10) |
                       (BITS(i, 10, 9) << 8) | (BIT(i, 6) << 7) |
                       (BIT(i, 7) << 6) | (BIT(i, 2) << 5) | (BIT(i, 11) << 4) |
                       (BITS(i, 5, 3) << 1);
  *op = (JOperands){.rd = 0, .offset = SEXT(imm, 12)};
  return true;
}

static inline bool decode_CB(uint32_t i, BOperands *op) {
  const unsigned imm = (BIT(i, 12) << 8) | (BITS(i, 6, 5) << 6) |
                       (BIT(i, 2) << 5) | (BITS(i, 11, 10) << 3) |
                       (BITS(i, 4, 3) << 1);
  *op = (BOperands){.rs1 = c_rs1p(i), .rs2 = 0, .offset = SEXT(imm, 9)};
  return true;
}

/* CL/CS share offsets. Stack loads use CI; stack stores use CSS. */
static inline unsigned c_word_offset(uint32_t i) {
  return (BIT(i, 5) << 6) | (BITS(i, 12, 10) << 3) | (BIT(i, 6) << 2);
}

static inline unsigned c_double_offset(uint32_t i) {
  return (BITS(i, 6, 5) << 6) | (BITS(i, 12, 10) << 3);
}

static inline unsigned c_ldsp_offset(uint32_t i) {
  return (BITS(i, 4, 2) << 6) | (BIT(i, 12) << 5) | (BITS(i, 6, 5) << 3);
}

static inline unsigned c_sdsp_offset(uint32_t i) {
  return (BITS(i, 9, 7) << 6) | (BITS(i, 12, 10) << 3);
}

static bool c_load(uint32_t i, IOperands *op, unsigned imm) {
  *op = (IOperands){.rd = c_rs2p(i), .rs1 = c_rs1p(i), .imm = imm};
  return true;
}

static bool c_store(uint32_t i, SOperands *op, unsigned imm) {
  *op = (SOperands){.rs1 = c_rs1p(i), .rs2 = c_rs2p(i), .imm = imm};
  return true;
}

static inline bool decode_CL_W(uint32_t i, IOperands *op) {
  return c_load(i, op, c_word_offset(i));
}

static inline bool decode_CL_D(uint32_t i, IOperands *op) {
  return c_load(i, op, c_double_offset(i));
}

static inline bool decode_CS_W(uint32_t i, SOperands *op) {
  return c_store(i, op, c_word_offset(i));
}

static inline bool decode_CS_D(uint32_t i, SOperands *op) {
  return c_store(i, op, c_double_offset(i));
}

static inline bool decode_CI_LWSP(uint32_t i, IOperands *op) {
  if (RD(i) == 0)
    return false;
  const unsigned imm =
      (BITS(i, 3, 2) << 6) | (BIT(i, 12) << 5) | (BITS(i, 6, 4) << 2);
  *op = (IOperands){.rd = RD(i), .rs1 = 2, .imm = imm};
  return true;
}

static inline bool decode_CI_LDSP(uint32_t i, IOperands *op) {
  if (RD(i) == 0)
    return false;
  *op = (IOperands){.rd = RD(i), .rs1 = 2, .imm = c_ldsp_offset(i)};
  return true;
}

static inline bool decode_CSS_W(uint32_t i, SOperands *op) {
  const unsigned imm = (BITS(i, 8, 7) << 6) | (BITS(i, 12, 9) << 2);
  *op = (SOperands){.rs1 = 2, .rs2 = c_rs2(i), .imm = imm};
  return true;
}

static inline bool decode_CSS_D(uint32_t i, SOperands *op) {
  *op = (SOperands){.rs1 = 2, .rs2 = c_rs2(i), .imm = c_sdsp_offset(i)};
  return true;
}

static inline bool decode_CL_FD(uint32_t i, FpLoadOperands *op) {
  *op = (FpLoadOperands){
      .fd = c_rs2p(i), .rs1 = c_rs1p(i), .imm = c_double_offset(i)};
  return true;
}

static inline bool decode_CS_FD(uint32_t i, FpStoreOperands *op) {
  *op = (FpStoreOperands){
      .rs1 = c_rs1p(i), .fs2 = c_rs2p(i), .imm = c_double_offset(i)};
  return true;
}

static inline bool decode_CI_FLDSP(uint32_t i, FpLoadOperands *op) {
  /* Unlike C.LDSP, this load accepts f0 as a destination. */
  *op = (FpLoadOperands){.fd = RD(i), .rs1 = 2, .imm = c_ldsp_offset(i)};
  return true;
}

static inline bool decode_CSS_FD(uint32_t i, FpStoreOperands *op) {
  *op = (FpStoreOperands){.rs1 = 2, .fs2 = c_rs2(i), .imm = c_sdsp_offset(i)};
  return true;
}

#ifdef CONFIG_RV_ZCB
static inline unsigned c_byte_offset(uint32_t i) {
  return (BIT(i, 5) << 1) | BIT(i, 6);
}

static inline bool decode_CL_B(uint32_t i, IOperands *op) {
  return c_load(i, op, c_byte_offset(i));
}

static inline bool decode_CS_B(uint32_t i, SOperands *op) {
  return c_store(i, op, c_byte_offset(i));
}

static inline bool decode_CL_H(uint32_t i, IOperands *op) {
  return c_load(i, op, BIT(i, 5) << 1);
}

static inline bool decode_CS_H(uint32_t i, SOperands *op) {
  return c_store(i, op, BIT(i, 5) << 1);
}

#ifdef CONFIG_RV_ZBB
static inline bool decode_CU(uint32_t i, UnaryOperands *op) {
  *op = (UnaryOperands){.rd = c_rs1p(i), .rs1 = c_rs1p(i)};
  return true;
}
#endif

#ifdef CONFIG_RV_ZBA
static inline bool decode_CU_ZEXT_W(uint32_t i, ROperands *op) {
  *op = (ROperands){.rd = c_rs1p(i), .rs1 = c_rs1p(i), .rs2 = 0};
  return true;
}
#endif

static inline bool decode_CU_NOT(uint32_t i, IOperands *op) {
  *op = (IOperands){.rd = c_rs1p(i), .rs1 = c_rs1p(i), .imm = UINT64_MAX};
  return true;
}

static inline bool decode_CU_ZEXT_B(uint32_t i, IOperands *op) {
  *op = (IOperands){.rd = c_rs1p(i), .rs1 = c_rs1p(i), .imm = 0xff};
  return true;
}
#endif

#endif /* RVISS_RISCV64_INSTR_C_OPERANDS_H */
