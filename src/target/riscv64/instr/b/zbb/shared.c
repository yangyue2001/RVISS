/*
 * SPDX-FileCopyrightText: 2026 ECOS Team <ecos-all@ict.ac.cn>
 *
 * SPDX-License-Identifier: MulanPSL-2.0
 */

#include "instr/exec.h"

#define INSTR DECLARE_EXEC
#include "shared.def"
#undef INSTR

TrapResult exec_andn(ExecContext *ctx, const ROperands *op) {
  gpr_write(ctx->hart, op->rd,
            gpr_read(ctx->hart, op->rs1) & ~gpr_read(ctx->hart, op->rs2));
  return trap_none();
}

TrapResult exec_orn(ExecContext *ctx, const ROperands *op) {
  gpr_write(ctx->hart, op->rd,
            gpr_read(ctx->hart, op->rs1) | ~gpr_read(ctx->hart, op->rs2));
  return trap_none();
}

TrapResult exec_xnor(ExecContext *ctx, const ROperands *op) {
  gpr_write(ctx->hart, op->rd,
            ~(gpr_read(ctx->hart, op->rs1) ^ gpr_read(ctx->hart, op->rs2)));
  return trap_none();
}

TrapResult exec_rev8(ExecContext *ctx, const UnaryOperands *op) {
  gpr_write(ctx->hart, op->rd, __builtin_bswap64(gpr_read(ctx->hart, op->rs1)));
  return trap_none();
}

/* Reduce both counts modulo the width so a zero rotate shifts by zero twice. */
static word_t rotate_right64(word_t value, unsigned count) {
  return (value >> (count & 63)) | (value << ((-count) & 63));
}

static word_t rotate_right_word(uint32_t value, unsigned count) {
  const uint32_t result = (value >> (count & 31)) | (value << ((-count) & 31));
  return SEXT(result, 32);
}

TrapResult exec_rol(ExecContext *ctx, const ROperands *op) {
  gpr_write(ctx->hart, op->rd,
            rotate_right64(gpr_read(ctx->hart, op->rs1),
                           -gpr_read(ctx->hart, op->rs2)));
  return trap_none();
}

TrapResult exec_ror(ExecContext *ctx, const ROperands *op) {
  gpr_write(ctx->hart, op->rd,
            rotate_right64(gpr_read(ctx->hart, op->rs1),
                           gpr_read(ctx->hart, op->rs2)));
  return trap_none();
}

TrapResult exec_rori(ExecContext *ctx, const ShiftOperands *op) {
  gpr_write(ctx->hart, op->rd,
            rotate_right64(gpr_read(ctx->hart, op->rs1), op->shamt));
  return trap_none();
}

TrapResult exec_rolw(ExecContext *ctx, const ROperands *op) {
  gpr_write(ctx->hart, op->rd,
            rotate_right_word(gpr_read(ctx->hart, op->rs1),
                              -gpr_read(ctx->hart, op->rs2)));
  return trap_none();
}

TrapResult exec_rorw(ExecContext *ctx, const ROperands *op) {
  gpr_write(ctx->hart, op->rd,
            rotate_right_word(gpr_read(ctx->hart, op->rs1),
                              gpr_read(ctx->hart, op->rs2)));
  return trap_none();
}

TrapResult exec_roriw(ExecContext *ctx, const ShiftOperands *op) {
  gpr_write(ctx->hart, op->rd,
            rotate_right_word(gpr_read(ctx->hart, op->rs1), op->shamt));
  return trap_none();
}
