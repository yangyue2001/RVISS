/*
 * SPDX-FileCopyrightText: 2026 ECOS Team <ecos-all@ict.ac.cn>
 *
 * SPDX-License-Identifier: MulanPSL-2.0
 */

#include "instr/exec.h"

/* GF(2) 多项式乘法。保留完整乘积，以便三条指令截取各自的 64 位。 */
static ExecResult carryless_multiply(ExecContext *ctx, const ROperands *op,
                                     unsigned shift) {
  unsigned __int128 multiplicand = gpr_read(ctx->hart, op->rs1);
  word_t multiplier = gpr_read(ctx->hart, op->rs2);
  unsigned __int128 product = 0;
  while (multiplier) {
    if (multiplier & 1)
      product ^= multiplicand;
    multiplicand <<= 1;
    multiplier >>= 1;
  }
  gpr_write(ctx->hart, op->rd, (word_t)(product >> shift));
  return exec_ok();
}

ExecResult exec_clmul(ExecContext *ctx, const ROperands *op) {
  return carryless_multiply(ctx, op, 0);
}
ExecResult exec_clmulr(ExecContext *ctx, const ROperands *op) {
  return carryless_multiply(ctx, op, 63);
}
ExecResult exec_clmulh(ExecContext *ctx, const ROperands *op) {
  return carryless_multiply(ctx, op, 64);
}
