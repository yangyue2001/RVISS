/*
 * SPDX-FileCopyrightText: 2026 ECOS Team <ecos-all@ict.ac.cn>
 *
 * SPDX-License-Identifier: MulanPSL-2.0
 */

#include "instr/exec.h"

#define INSTR DECLARE_EXEC
#include "Zbs.def"
#undef INSTR

static word_t bit_mask(word_t index) { return UINT64_C(1) << (index & 63); }

TrapResult exec_bclr(ExecContext *ctx, const ROperands *op) {
  gpr_write(ctx->hart, op->rd,
            gpr_read(ctx->hart, op->rs1) &
                ~bit_mask(gpr_read(ctx->hart, op->rs2)));
  return trap_none();
}

TrapResult exec_bclri(ExecContext *ctx, const BitIndexOperands *op) {
  gpr_write(ctx->hart, op->rd,
            gpr_read(ctx->hart, op->rs1) & ~bit_mask(op->index));
  return trap_none();
}

TrapResult exec_binv(ExecContext *ctx, const ROperands *op) {
  gpr_write(ctx->hart, op->rd,
            gpr_read(ctx->hart, op->rs1) ^
                bit_mask(gpr_read(ctx->hart, op->rs2)));
  return trap_none();
}

TrapResult exec_binvi(ExecContext *ctx, const BitIndexOperands *op) {
  gpr_write(ctx->hart, op->rd,
            gpr_read(ctx->hart, op->rs1) ^ bit_mask(op->index));
  return trap_none();
}

TrapResult exec_bset(ExecContext *ctx, const ROperands *op) {
  gpr_write(ctx->hart, op->rd,
            gpr_read(ctx->hart, op->rs1) |
                bit_mask(gpr_read(ctx->hart, op->rs2)));
  return trap_none();
}

TrapResult exec_bseti(ExecContext *ctx, const BitIndexOperands *op) {
  gpr_write(ctx->hart, op->rd,
            gpr_read(ctx->hart, op->rs1) | bit_mask(op->index));
  return trap_none();
}

TrapResult exec_bext(ExecContext *ctx, const ROperands *op) {
  gpr_write(
      ctx->hart, op->rd,
      BIT(gpr_read(ctx->hart, op->rs1), gpr_read(ctx->hart, op->rs2) & 63));
  return trap_none();
}

TrapResult exec_bexti(ExecContext *ctx, const BitIndexOperands *op) {
  gpr_write(ctx->hart, op->rd, BIT(gpr_read(ctx->hart, op->rs1), op->index));
  return trap_none();
}
