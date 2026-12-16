/*
 * SPDX-FileCopyrightText: 2026 ECOS Team <ecos-all@ict.ac.cn>
 *
 * SPDX-License-Identifier: MulanPSL-2.0
 */

#include "instr/exec.h"

ExecResult exec_sh1add(ExecContext* ctx, const ROperands* op) {
  gpr_write(ctx->hart, op->rd,
            (gpr_read(ctx->hart, op->rs1) << 1) + gpr_read(ctx->hart, op->rs2));
  return exec_ok();
}

ExecResult exec_sh2add(ExecContext* ctx, const ROperands* op) {
  gpr_write(ctx->hart, op->rd,
            (gpr_read(ctx->hart, op->rs1) << 2) + gpr_read(ctx->hart, op->rs2));
  return exec_ok();
}

ExecResult exec_sh3add(ExecContext* ctx, const ROperands* op) {
  gpr_write(ctx->hart, op->rd,
            (gpr_read(ctx->hart, op->rs1) << 3) + gpr_read(ctx->hart, op->rs2));
  return exec_ok();
}

/* .uw 仅将 rs1 的低 32 位零扩展；移位和相加都在 XLEN 位上进行。 */
static ExecResult shift_add_uw(ExecContext* ctx, const ROperands* op,
                               unsigned shift) {
  const word_t index = (uint32_t)gpr_read(ctx->hart, op->rs1);
  gpr_write(ctx->hart, op->rd, (index << shift) + gpr_read(ctx->hart, op->rs2));
  return exec_ok();
}

ExecResult exec_add_uw(ExecContext* ctx, const ROperands* op) {
  return shift_add_uw(ctx, op, 0);
}
ExecResult exec_sh1add_uw(ExecContext* ctx, const ROperands* op) {
  return shift_add_uw(ctx, op, 1);
}
ExecResult exec_sh2add_uw(ExecContext* ctx, const ROperands* op) {
  return shift_add_uw(ctx, op, 2);
}
ExecResult exec_sh3add_uw(ExecContext* ctx, const ROperands* op) {
  return shift_add_uw(ctx, op, 3);
}

ExecResult exec_slli_uw(ExecContext* ctx, const ShiftOperands* op) {
  const word_t value = (uint32_t)gpr_read(ctx->hart, op->rs1);
  gpr_write(ctx->hart, op->rd, value << op->shamt);
  return exec_ok();
}
