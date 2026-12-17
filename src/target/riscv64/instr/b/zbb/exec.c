/*
 * SPDX-FileCopyrightText: 2026 ECOS Team <ecos-all@ict.ac.cn>
 *
 * SPDX-License-Identifier: MulanPSL-2.0
 */

#include "instr/exec.h"

ExecResult exec_clzw(ExecContext *ctx, const UnaryOperands *op) {
  const uint32_t value = gpr_read(ctx->hart, op->rs1);
  gpr_write(ctx->hart, op->rd, value ? __builtin_clz(value) : 32);
  return exec_ok();
}

ExecResult exec_ctz(ExecContext *ctx, const UnaryOperands *op) {
  const word_t value = gpr_read(ctx->hart, op->rs1);
  gpr_write(ctx->hart, op->rd, value ? __builtin_ctzll(value) : 64);
  return exec_ok();
}

ExecResult exec_clz(ExecContext *ctx, const UnaryOperands *op) {
  const word_t value = gpr_read(ctx->hart, op->rs1);
  gpr_write(ctx->hart, op->rd, value ? __builtin_clzll(value) : 64);
  return exec_ok();
}

ExecResult exec_orc_b(ExecContext *ctx, const UnaryOperands *op) {
  const word_t value = gpr_read(ctx->hart, op->rs1);
  word_t result = 0;
  for (unsigned shift = 0; shift < 64; shift += 8) {
    const word_t mask = UINT64_C(0xff) << shift;
    if (value & mask)
      result |= mask;
  }
  gpr_write(ctx->hart, op->rd, result);
  return exec_ok();
}

ExecResult exec_rev8(ExecContext *ctx, const UnaryOperands *op) {
  gpr_write(ctx->hart, op->rd, __builtin_bswap64(gpr_read(ctx->hart, op->rs1)));
  return exec_ok();
}

ExecResult exec_max(ExecContext *ctx, const ROperands *op) {
  const sword_t a = gpr_read(ctx->hart, op->rs1),
                b = gpr_read(ctx->hart, op->rs2);
  gpr_write(ctx->hart, op->rd, a > b ? a : b);
  return exec_ok();
}

ExecResult exec_andn(ExecContext *ctx, const ROperands *op) {
  gpr_write(ctx->hart, op->rd,
            gpr_read(ctx->hart, op->rs1) & ~gpr_read(ctx->hart, op->rs2));
  return exec_ok();
}

ExecResult exec_orn(ExecContext *ctx, const ROperands *op) {
  gpr_write(ctx->hart, op->rd,
            gpr_read(ctx->hart, op->rs1) | ~gpr_read(ctx->hart, op->rs2));
  return exec_ok();
}

ExecResult exec_xnor(ExecContext *ctx, const ROperands *op) {
  gpr_write(ctx->hart, op->rd,
            ~(gpr_read(ctx->hart, op->rs1) ^ gpr_read(ctx->hart, op->rs2)));
  return exec_ok();
}

ExecResult exec_cpop(ExecContext *ctx, const UnaryOperands *op) {
  gpr_write(ctx->hart, op->rd,
            __builtin_popcountll(gpr_read(ctx->hart, op->rs1)));
  return exec_ok();
}

ExecResult exec_cpopw(ExecContext *ctx, const UnaryOperands *op) {
  gpr_write(ctx->hart, op->rd,
            __builtin_popcount((uint32_t)gpr_read(ctx->hart, op->rs1)));
  return exec_ok();
}

ExecResult exec_ctzw(ExecContext *ctx, const UnaryOperands *op) {
  const uint32_t value = gpr_read(ctx->hart, op->rs1);
  gpr_write(ctx->hart, op->rd, value ? __builtin_ctz(value) : 32);
  return exec_ok();
}

ExecResult exec_min(ExecContext *ctx, const ROperands *op) {
  const sword_t a = gpr_read(ctx->hart, op->rs1),
                b = gpr_read(ctx->hart, op->rs2);
  gpr_write(ctx->hart, op->rd, a < b ? a : b);
  return exec_ok();
}

ExecResult exec_minu(ExecContext *ctx, const ROperands *op) {
  const word_t a = gpr_read(ctx->hart, op->rs1),
               b = gpr_read(ctx->hart, op->rs2);
  gpr_write(ctx->hart, op->rd, a < b ? a : b);
  return exec_ok();
}

ExecResult exec_maxu(ExecContext *ctx, const ROperands *op) {
  const word_t a = gpr_read(ctx->hart, op->rs1),
               b = gpr_read(ctx->hart, op->rs2);
  gpr_write(ctx->hart, op->rd, a > b ? a : b);
  return exec_ok();
}

ExecResult exec_sext_b(ExecContext *ctx, const UnaryOperands *op) {
  gpr_write(ctx->hart, op->rd, SEXT(gpr_read(ctx->hart, op->rs1), 8));
  return exec_ok();
}

ExecResult exec_sext_h(ExecContext *ctx, const UnaryOperands *op) {
  gpr_write(ctx->hart, op->rd, SEXT(gpr_read(ctx->hart, op->rs1), 16));
  return exec_ok();
}

ExecResult exec_zext_h(ExecContext *ctx, const UnaryOperands *op) {
  gpr_write(ctx->hart, op->rd, (uint16_t)gpr_read(ctx->hart, op->rs1));
  return exec_ok();
}

/* Reduce both counts modulo the width so a zero rotate shifts by zero twice. */
static word_t rotate_right64(word_t value, unsigned count) {
  return (value >> (count & 63)) | (value << ((-count) & 63));
}

static word_t rotate_right_word(uint32_t value, unsigned count) {
  const uint32_t result = (value >> (count & 31)) | (value << ((-count) & 31));
  return SEXT(result, 32);
}

ExecResult exec_rol(ExecContext *ctx, const ROperands *op) {
  gpr_write(ctx->hart, op->rd,
            rotate_right64(gpr_read(ctx->hart, op->rs1),
                           -gpr_read(ctx->hart, op->rs2)));
  return exec_ok();
}

ExecResult exec_ror(ExecContext *ctx, const ROperands *op) {
  gpr_write(ctx->hart, op->rd,
            rotate_right64(gpr_read(ctx->hart, op->rs1),
                           gpr_read(ctx->hart, op->rs2)));
  return exec_ok();
}

ExecResult exec_rori(ExecContext *ctx, const ShiftOperands *op) {
  gpr_write(ctx->hart, op->rd,
            rotate_right64(gpr_read(ctx->hart, op->rs1), op->shamt));
  return exec_ok();
}

ExecResult exec_rolw(ExecContext *ctx, const ROperands *op) {
  gpr_write(ctx->hart, op->rd,
            rotate_right_word(gpr_read(ctx->hart, op->rs1),
                              -gpr_read(ctx->hart, op->rs2)));
  return exec_ok();
}

ExecResult exec_rorw(ExecContext *ctx, const ROperands *op) {
  gpr_write(ctx->hart, op->rd,
            rotate_right_word(gpr_read(ctx->hart, op->rs1),
                              gpr_read(ctx->hart, op->rs2)));
  return exec_ok();
}

ExecResult exec_roriw(ExecContext *ctx, const ShiftOperands *op) {
  gpr_write(ctx->hart, op->rd,
            rotate_right_word(gpr_read(ctx->hart, op->rs1), op->shamt));
  return exec_ok();
}
