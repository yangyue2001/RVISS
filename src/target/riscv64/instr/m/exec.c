/*
 * SPDX-FileCopyrightText: 2026 ECOS Team <ecos-all@ict.ac.cn>
 *
 * SPDX-License-Identifier: MulanPSL-2.0
 */

#include "instr/exec.h"
#include "encoding.h"

#define INSTR DECLARE_EXEC
#include "m.def"
#undef INSTR

static word_t div_signed(word_t a, word_t b) {
  if (b == 0)
    return UINT64_MAX;
  if (a == UINT64_C(0x8000000000000000) && b == UINT64_MAX)
    return a;
  return (word_t)((sword_t)a / (sword_t)b);
}

static word_t rem_signed(word_t a, word_t b) {
  if (b == 0)
    return a;
  if (a == UINT64_C(0x8000000000000000) && b == UINT64_MAX)
    return 0;
  return (word_t)((sword_t)a % (sword_t)b);
}

static word_t div_unsigned(word_t a, word_t b) {
  return b == 0 ? UINT64_MAX : a / b;
}

static word_t rem_unsigned(word_t a, word_t b) { return b == 0 ? a : a % b; }

static word_t word_div(word_t a, word_t b) {
  const int32_t lhs = (int32_t)a;
  const int32_t rhs = (int32_t)b;
  if (rhs == 0)
    return UINT64_MAX;
  if (lhs == INT32_MIN && rhs == -1)
    return (word_t)(sword_t)lhs;
  return (word_t)(sword_t)(lhs / rhs);
}

static word_t word_rem(word_t a, word_t b) {
  const int32_t lhs = (int32_t)a;
  const int32_t rhs = (int32_t)b;
  if (rhs == 0)
    return (word_t)(sword_t)lhs;
  if (lhs == INT32_MIN && rhs == -1)
    return 0;
  return (word_t)(sword_t)(lhs % rhs);
}

static word_t word_divu(word_t a, word_t b) {
  const uint32_t lhs = (uint32_t)a;
  const uint32_t rhs = (uint32_t)b;
  const uint32_t result = rhs == 0 ? UINT32_MAX : lhs / rhs;
  return ext_s32(result);
}

static word_t word_remu(word_t a, word_t b) {
  const uint32_t lhs = (uint32_t)a;
  const uint32_t rhs = (uint32_t)b;
  const uint32_t result = rhs == 0 ? lhs : lhs % rhs;
  return ext_s32(result);
}

TrapResult exec_div(ExecContext *ctx, const ROperands *op) {
  const word_t result =
      div_signed(gpr_read(ctx->hart, op->rs1), gpr_read(ctx->hart, op->rs2));
  gpr_write(ctx->hart, op->rd, result);
  return trap_none();
}
TrapResult exec_divu(ExecContext *ctx, const ROperands *op) {
  const word_t result =
      div_unsigned(gpr_read(ctx->hart, op->rs1), gpr_read(ctx->hart, op->rs2));
  gpr_write(ctx->hart, op->rd, result);
  return trap_none();
}
TrapResult exec_rem(ExecContext *ctx, const ROperands *op) {
  const word_t result =
      rem_signed(gpr_read(ctx->hart, op->rs1), gpr_read(ctx->hart, op->rs2));
  gpr_write(ctx->hart, op->rd, result);
  return trap_none();
}
TrapResult exec_remu(ExecContext *ctx, const ROperands *op) {
  const word_t result =
      rem_unsigned(gpr_read(ctx->hart, op->rs1), gpr_read(ctx->hart, op->rs2));
  gpr_write(ctx->hart, op->rd, result);
  return trap_none();
}
TrapResult exec_divw(ExecContext *ctx, const ROperands *op) {
  const word_t result =
      word_div(gpr_read(ctx->hart, op->rs1), gpr_read(ctx->hart, op->rs2));
  gpr_write(ctx->hart, op->rd, result);
  return trap_none();
}
TrapResult exec_divuw(ExecContext *ctx, const ROperands *op) {
  const word_t result =
      word_divu(gpr_read(ctx->hart, op->rs1), gpr_read(ctx->hart, op->rs2));
  gpr_write(ctx->hart, op->rd, result);
  return trap_none();
}
TrapResult exec_remw(ExecContext *ctx, const ROperands *op) {
  const word_t result =
      word_rem(gpr_read(ctx->hart, op->rs1), gpr_read(ctx->hart, op->rs2));
  gpr_write(ctx->hart, op->rd, result);
  return trap_none();
}
TrapResult exec_remuw(ExecContext *ctx, const ROperands *op) {
  const word_t result =
      word_remu(gpr_read(ctx->hart, op->rs1), gpr_read(ctx->hart, op->rs2));
  gpr_write(ctx->hart, op->rd, result);
  return trap_none();
}
