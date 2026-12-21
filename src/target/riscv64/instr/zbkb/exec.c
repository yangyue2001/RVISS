/*
 * SPDX-FileCopyrightText: 2026 ECOS Team <ecos-all@ict.ac.cn>
 *
 * SPDX-License-Identifier: MulanPSL-2.0
 */

#include "instr/exec.h"

#define INSTR DECLARE_EXEC
#include "zbkb.def"
#undef INSTR

TrapResult exec_brev8(ExecContext *ctx, const UnaryOperands *op) {
  word_t value = gpr_read(ctx->hart, op->rs1);
  /* Swap adjacent groups of 1, 2 and 4 bits within each byte. */
  const word_t bits = UINT64_C(0x5555555555555555);
  const word_t pairs = UINT64_C(0x3333333333333333);
  const word_t nibbles = UINT64_C(0x0f0f0f0f0f0f0f0f);
  value = ((value >> 1) & bits) | ((value & bits) << 1);
  value = ((value >> 2) & pairs) | ((value & pairs) << 2);
  value = ((value >> 4) & nibbles) | ((value & nibbles) << 4);
  gpr_write(ctx->hart, op->rd, value);
  return trap_none();
}

TrapResult exec_pack(ExecContext *ctx, const ROperands *op) {
  word_t value = (gpr_read(ctx->hart, op->rs2) << 32) |
                 (uint32_t)gpr_read(ctx->hart, op->rs1);
  gpr_write(ctx->hart, op->rd, value);
  return trap_none();
}

TrapResult exec_packh(ExecContext *ctx, const ROperands *op) {
  const uint8_t lo = gpr_read(ctx->hart, op->rs1),
                hi = gpr_read(ctx->hart, op->rs2);
  gpr_write(ctx->hart, op->rd, ((word_t)hi << 8) | lo);
  return trap_none();
}

TrapResult exec_packw(ExecContext *ctx, const ROperands *op) {
  const uint16_t lo = gpr_read(ctx->hart, op->rs1),
                 hi = gpr_read(ctx->hart, op->rs2);
  const uint32_t value = ((uint32_t)hi << 16) | lo;
  gpr_write(ctx->hart, op->rd, SEXT(value, 32));
  return trap_none();
}
