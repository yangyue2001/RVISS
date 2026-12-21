/*
 * SPDX-FileCopyrightText: 2026 ECOS Team <ecos-all@ict.ac.cn>
 *
 * SPDX-License-Identifier: MulanPSL-2.0
 */

#include "instr/exec.h"

#define INSTR DECLARE_EXEC
#include "zbc.def"
#undef INSTR

/* Keep the full GF(2) product so each instruction can select its 64 bits. */
static TrapResult carryless_multiply(ExecContext *ctx, const ROperands *op,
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
  return trap_none();
}

TrapResult exec_clmul(ExecContext *ctx, const ROperands *op) {
  return carryless_multiply(ctx, op, 0);
}
TrapResult exec_clmulr(ExecContext *ctx, const ROperands *op) {
  return carryless_multiply(ctx, op, 63);
}
TrapResult exec_clmulh(ExecContext *ctx, const ROperands *op) {
  return carryless_multiply(ctx, op, 64);
}
