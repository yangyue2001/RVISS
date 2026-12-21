/*
 * SPDX-FileCopyrightText: 2026 ECOS Team <ecos-all@ict.ac.cn>
 *
 * SPDX-License-Identifier: MulanPSL-2.0
 */

#include "instr/exec.h"

#define INSTR DECLARE_EXEC
#include "Zba.def"
#undef INSTR

TrapResult exec_sh1add(ExecContext *ctx, const ROperands *op) {
  gpr_write(ctx->hart, op->rd,
            (gpr_read(ctx->hart, op->rs1) << 1) + gpr_read(ctx->hart, op->rs2));
  return trap_none();
}

TrapResult exec_sh2add(ExecContext *ctx, const ROperands *op) {
  gpr_write(ctx->hart, op->rd,
            (gpr_read(ctx->hart, op->rs1) << 2) + gpr_read(ctx->hart, op->rs2));
  return trap_none();
}

TrapResult exec_sh3add(ExecContext *ctx, const ROperands *op) {
  gpr_write(ctx->hart, op->rd,
            (gpr_read(ctx->hart, op->rs1) << 3) + gpr_read(ctx->hart, op->rs2));
  return trap_none();
}

/* .uw zero-extends rs1[31:0] only. Shift and add at XLEN width. */
static TrapResult shift_add_uw(ExecContext *ctx, const ROperands *op,
                               unsigned shift) {
  const word_t index = (uint32_t)gpr_read(ctx->hart, op->rs1);
  gpr_write(ctx->hart, op->rd, (index << shift) + gpr_read(ctx->hart, op->rs2));
  return trap_none();
}

TrapResult exec_add_uw(ExecContext *ctx, const ROperands *op) {
  return shift_add_uw(ctx, op, 0);
}
TrapResult exec_sh1add_uw(ExecContext *ctx, const ROperands *op) {
  return shift_add_uw(ctx, op, 1);
}
TrapResult exec_sh2add_uw(ExecContext *ctx, const ROperands *op) {
  return shift_add_uw(ctx, op, 2);
}
TrapResult exec_sh3add_uw(ExecContext *ctx, const ROperands *op) {
  return shift_add_uw(ctx, op, 3);
}

TrapResult exec_slli_uw(ExecContext *ctx, const ShiftOperands *op) {
  const word_t value = (uint32_t)gpr_read(ctx->hart, op->rs1);
  gpr_write(ctx->hart, op->rd, value << op->shamt);
  return trap_none();
}
