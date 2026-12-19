/*
 * SPDX-FileCopyrightText: 2026 ECOS Team <ecos-all@ict.ac.cn>
 *
 * SPDX-License-Identifier: MulanPSL-2.0
 */

#include "instr/exec.h"

#define INSTR DECLARE_EXEC
#include "zicond.def"
#undef INSTR

ExecResult exec_czero_eqz(ExecContext *ctx, const ROperands *op) {
  word_t value =
      gpr_read(ctx->hart, op->rs2) == 0 ? 0 : gpr_read(ctx->hart, op->rs1);
  return exec_write_gpr(ctx, op->rd, value);
}

ExecResult exec_czero_nez(ExecContext *ctx, const ROperands *op) {
  word_t value =
      gpr_read(ctx->hart, op->rs2) != 0 ? 0 : gpr_read(ctx->hart, op->rs1);
  return exec_write_gpr(ctx, op->rd, value);
}
