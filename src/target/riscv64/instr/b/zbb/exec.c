/*
 * SPDX-FileCopyrightText: 2026 ECOS Team <ecos-all@ict.ac.cn>
 *
 * SPDX-License-Identifier: MulanPSL-2.0
 */

#include "instr/exec.h"

#define INSTR DECLARE_EXEC
#include "Zbb.def"
#undef INSTR

TrapResult exec_clzw(ExecContext *ctx, const UnaryOperands *op) {
  const uint32_t value = gpr_read(ctx->hart, op->rs1);
  gpr_write(ctx->hart, op->rd, value ? __builtin_clz(value) : 32);
  return trap_none();
}

TrapResult exec_ctz(ExecContext *ctx, const UnaryOperands *op) {
  const word_t value = gpr_read(ctx->hart, op->rs1);
  gpr_write(ctx->hart, op->rd, value ? __builtin_ctzll(value) : 64);
  return trap_none();
}

TrapResult exec_clz(ExecContext *ctx, const UnaryOperands *op) {
  const word_t value = gpr_read(ctx->hart, op->rs1);
  gpr_write(ctx->hart, op->rd, value ? __builtin_clzll(value) : 64);
  return trap_none();
}

TrapResult exec_orc_b(ExecContext *ctx, const UnaryOperands *op) {
  const word_t value = gpr_read(ctx->hart, op->rs1);
  word_t result = 0;
  for (unsigned shift = 0; shift < 64; shift += 8) {
    const word_t mask = UINT64_C(0xff) << shift;
    if (value & mask)
      result |= mask;
  }
  gpr_write(ctx->hart, op->rd, result);
  return trap_none();
}

TrapResult exec_max(ExecContext *ctx, const ROperands *op) {
  const sword_t a = gpr_read(ctx->hart, op->rs1),
                b = gpr_read(ctx->hart, op->rs2);
  gpr_write(ctx->hart, op->rd, a > b ? a : b);
  return trap_none();
}

TrapResult exec_cpop(ExecContext *ctx, const UnaryOperands *op) {
  gpr_write(ctx->hart, op->rd,
            __builtin_popcountll(gpr_read(ctx->hart, op->rs1)));
  return trap_none();
}

TrapResult exec_cpopw(ExecContext *ctx, const UnaryOperands *op) {
  gpr_write(ctx->hart, op->rd,
            __builtin_popcount((uint32_t)gpr_read(ctx->hart, op->rs1)));
  return trap_none();
}

TrapResult exec_ctzw(ExecContext *ctx, const UnaryOperands *op) {
  const uint32_t value = gpr_read(ctx->hart, op->rs1);
  gpr_write(ctx->hart, op->rd, value ? __builtin_ctz(value) : 32);
  return trap_none();
}

TrapResult exec_min(ExecContext *ctx, const ROperands *op) {
  const sword_t a = gpr_read(ctx->hart, op->rs1),
                b = gpr_read(ctx->hart, op->rs2);
  gpr_write(ctx->hart, op->rd, a < b ? a : b);
  return trap_none();
}

TrapResult exec_minu(ExecContext *ctx, const ROperands *op) {
  const word_t a = gpr_read(ctx->hart, op->rs1),
               b = gpr_read(ctx->hart, op->rs2);
  gpr_write(ctx->hart, op->rd, a < b ? a : b);
  return trap_none();
}

TrapResult exec_maxu(ExecContext *ctx, const ROperands *op) {
  const word_t a = gpr_read(ctx->hart, op->rs1),
               b = gpr_read(ctx->hart, op->rs2);
  gpr_write(ctx->hart, op->rd, a > b ? a : b);
  return trap_none();
}

TrapResult exec_sext_b(ExecContext *ctx, const UnaryOperands *op) {
  gpr_write(ctx->hart, op->rd, SEXT(gpr_read(ctx->hart, op->rs1), 8));
  return trap_none();
}

TrapResult exec_sext_h(ExecContext *ctx, const UnaryOperands *op) {
  gpr_write(ctx->hart, op->rd, SEXT(gpr_read(ctx->hart, op->rs1), 16));
  return trap_none();
}

TrapResult exec_zext_h(ExecContext *ctx, const UnaryOperands *op) {
  gpr_write(ctx->hart, op->rd, (uint16_t)gpr_read(ctx->hart, op->rs1));
  return trap_none();
}
