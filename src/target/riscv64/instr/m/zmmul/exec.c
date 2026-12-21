/*
 * SPDX-FileCopyrightText: 2026 ECOS Team <ecos-all@ict.ac.cn>
 *
 * SPDX-License-Identifier: MulanPSL-2.0
 */

#include "instr/exec.h"
#include "encoding.h"

#define INSTR DECLARE_EXEC
#include "zmmul.def"
#undef INSTR

static word_t mulh(word_t a, word_t b) {
  const __int128 product = (__int128)(sword_t)a * (__int128)(sword_t)b;
  return (word_t)((unsigned __int128)product >> 64);
}

static word_t mulhsu(word_t a, word_t b) {
  const __int128 product = (__int128)(sword_t)a * (__int128)b;
  return (word_t)((unsigned __int128)product >> 64);
}

static word_t mulhu(word_t a, word_t b) {
  return (word_t)(((unsigned __int128)a * b) >> 64);
}

TrapResult exec_mul(ExecContext *ctx, const ROperands *op) {
  const word_t result =
      gpr_read(ctx->hart, op->rs1) * gpr_read(ctx->hart, op->rs2);
  gpr_write(ctx->hart, op->rd, result);
  return trap_none();
}
TrapResult exec_mulh(ExecContext *ctx, const ROperands *op) {
  const word_t result =
      mulh(gpr_read(ctx->hart, op->rs1), gpr_read(ctx->hart, op->rs2));
  gpr_write(ctx->hart, op->rd, result);
  return trap_none();
}
TrapResult exec_mulhsu(ExecContext *ctx, const ROperands *op) {
  const word_t result =
      mulhsu(gpr_read(ctx->hart, op->rs1), gpr_read(ctx->hart, op->rs2));
  gpr_write(ctx->hart, op->rd, result);
  return trap_none();
}
TrapResult exec_mulhu(ExecContext *ctx, const ROperands *op) {
  const word_t result =
      mulhu(gpr_read(ctx->hart, op->rs1), gpr_read(ctx->hart, op->rs2));
  gpr_write(ctx->hart, op->rd, result);
  return trap_none();
}
TrapResult exec_mulw(ExecContext *ctx, const ROperands *op) {
  const uint32_t product = (uint32_t)gpr_read(ctx->hart, op->rs1) *
                           (uint32_t)gpr_read(ctx->hart, op->rs2);
  gpr_write(ctx->hart, op->rd, ext_s32(product));
  return trap_none();
}
