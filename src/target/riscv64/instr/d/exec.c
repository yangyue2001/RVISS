/*
 * SPDX-FileCopyrightText: 2026 ECOS Team <ecos-all@ict.ac.cn>
 *
 * SPDX-License-Identifier: MulanPSL-2.0
 */

#include "instr/exec.h"
#include "access.h"
#include "instr/fp/exec_common.h"

#define INSTR DECLARE_EXEC
#include "d.def"
#undef INSTR

static word_t fp64_classify(word_t value) {
  return fp_classify_bits(value, FP64_MANT_BITS, FP64_EXP_BITS);
}

static word_t fp64_add(word_t lhs, word_t rhs) {
  return f64_add((float64_t){lhs}, (float64_t){rhs}).v;
}

static word_t fp64_sub(word_t lhs, word_t rhs) {
  return f64_sub((float64_t){lhs}, (float64_t){rhs}).v;
}

static word_t fp64_mul(word_t lhs, word_t rhs) {
  return f64_mul((float64_t){lhs}, (float64_t){rhs}).v;
}

static word_t fp64_div(word_t lhs, word_t rhs) {
  return f64_div((float64_t){lhs}, (float64_t){rhs}).v;
}

static word_t fp64_sqrt(word_t value) { return f64_sqrt((float64_t){value}).v; }

static word_t fp64_fma(word_t lhs, word_t rhs, word_t addend) {
  return f64_mulAdd((float64_t){lhs}, (float64_t){rhs}, (float64_t){addend}).v;
}

static bool fp64_eq(word_t lhs, word_t rhs) {
  return f64_eq((float64_t){lhs}, (float64_t){rhs});
}

static bool fp64_lt(word_t lhs, word_t rhs) {
  return f64_lt((float64_t){lhs}, (float64_t){rhs});
}

static bool fp64_le(word_t lhs, word_t rhs) {
  return f64_le((float64_t){lhs}, (float64_t){rhs});
}

static word_t fp64_to_i32(word_t value, uint_fast8_t rm, bool exact) {
  return (word_t)(int_fast32_t)f64_to_i32((float64_t){value}, rm, exact);
}

static word_t fp64_to_ui32(word_t value, uint_fast8_t rm, bool exact) {
  return (word_t)(uint_fast32_t)f64_to_ui32((float64_t){value}, rm, exact);
}

static word_t fp64_to_i64(word_t value, uint_fast8_t rm, bool exact) {
  return (word_t)(int_fast64_t)f64_to_i64((float64_t){value}, rm, exact);
}

static word_t fp64_to_ui64(word_t value, uint_fast8_t rm, bool exact) {
  return (word_t)(uint_fast64_t)f64_to_ui64((float64_t){value}, rm, exact);
}

static word_t fp64_from_i32(word_t value) {
  return i32_to_f64((int32_t)value).v;
}

static word_t fp64_from_ui32(word_t value) {
  return ui32_to_f64((uint32_t)value).v;
}

static word_t fp64_from_i64(word_t value) {
  return i64_to_f64((int64_t)value).v;
}

static word_t fp64_from_ui64(word_t value) { return ui64_to_f64(value).v; }

static word_t fp64_from_s(word_t value) {
  return f32_to_f64((float32_t){(uint32_t)value}).v;
}

static word_t fp64_to_s(word_t value) {
  return f64_to_f32((float64_t){value}).v;
}

ExecResult exec_fld(ExecContext *ctx, const FpLoadOperands *op) {
  if (!fp_enabled(ctx->hart))
    return fp_illegal(ctx);
  const vaddr_t addr = vaddr_from_bits(gpr_read(ctx->hart, op->rs1) + op->imm);
  const MemResult mem = riscv_load(ctx->hart, addr, 8);
  if (mem.exception)
    return exec_trap(mem.cause, mem.tval);
  fp64_write(ctx->hart, op->fd, mem.data);
  fp_mark_dirty(ctx->hart);
  return exec_ok();
}

ExecResult exec_fsd(ExecContext *ctx, const FpStoreOperands *op) {
  if (!fp_enabled(ctx->hart))
    return fp_illegal(ctx);
  const vaddr_t addr = vaddr_from_bits(gpr_read(ctx->hart, op->rs1) + op->imm);
  const MemResult mem =
      riscv_store(ctx->hart, addr, 8, ctx->hart->fpr[op->fs2]);
  if (mem.exception)
    return exec_trap(mem.cause, mem.tval);
  return exec_ok();
}

ExecResult exec_fmadd_d(ExecContext *ctx, const FpFmaOperands *op) {
  return fp_fma(ctx, op, fp64_read, fp64_write, fp64_fma, FP64_SIGN_BIT, false,
                false);
}

ExecResult exec_fmsub_d(ExecContext *ctx, const FpFmaOperands *op) {
  return fp_fma(ctx, op, fp64_read, fp64_write, fp64_fma, FP64_SIGN_BIT, false,
                true);
}

ExecResult exec_fnmsub_d(ExecContext *ctx, const FpFmaOperands *op) {
  return fp_fma(ctx, op, fp64_read, fp64_write, fp64_fma, FP64_SIGN_BIT, true,
                false);
}

ExecResult exec_fnmadd_d(ExecContext *ctx, const FpFmaOperands *op) {
  return fp_fma(ctx, op, fp64_read, fp64_write, fp64_fma, FP64_SIGN_BIT, true,
                true);
}

ExecResult exec_fadd_d(ExecContext *ctx, const FpBinaryOperands *op) {
  return fp_binary(ctx, op, fp64_read, fp64_write, fp64_add);
}

ExecResult exec_fsub_d(ExecContext *ctx, const FpBinaryOperands *op) {
  return fp_binary(ctx, op, fp64_read, fp64_write, fp64_sub);
}

ExecResult exec_fmul_d(ExecContext *ctx, const FpBinaryOperands *op) {
  return fp_binary(ctx, op, fp64_read, fp64_write, fp64_mul);
}

ExecResult exec_fdiv_d(ExecContext *ctx, const FpBinaryOperands *op) {
  return fp_binary(ctx, op, fp64_read, fp64_write, fp64_div);
}

ExecResult exec_fsqrt_d(ExecContext *ctx, const FpUnaryOperands *op) {
  return fp_unary(ctx, op, fp64_read, fp64_write, fp64_sqrt);
}

ExecResult exec_fclass_d(ExecContext *ctx, const FpToGprOperands *op) {
  return fp_classify(ctx, op, fp64_read, fp64_classify);
}

ExecResult exec_fcvt_l_d(ExecContext *ctx, const FpToIntOperands *op) {
  return fp_to_int(ctx, op, fp64_read, fp64_to_i64, false);
}

ExecResult exec_fcvt_lu_d(ExecContext *ctx, const FpToIntOperands *op) {
  return fp_to_int(ctx, op, fp64_read, fp64_to_ui64, false);
}

ExecResult exec_fcvt_w_d(ExecContext *ctx, const FpToIntOperands *op) {
  return fp_to_int(ctx, op, fp64_read, fp64_to_i32, true);
}

ExecResult exec_fcvt_wu_d(ExecContext *ctx, const FpToIntOperands *op) {
  return fp_to_int(ctx, op, fp64_read, fp64_to_ui32, true);
}

ExecResult exec_fcvt_d_l(ExecContext *ctx, const IntToFpOperands *op) {
  return fp_from_int(ctx, op, fp64_write, fp64_from_i64);
}

ExecResult exec_fcvt_d_lu(ExecContext *ctx, const IntToFpOperands *op) {
  return fp_from_int(ctx, op, fp64_write, fp64_from_ui64);
}

ExecResult exec_fcvt_d_w(ExecContext *ctx, const IntToFpOperands *op) {
  return fp_from_int(ctx, op, fp64_write, fp64_from_i32);
}

ExecResult exec_fcvt_d_wu(ExecContext *ctx, const IntToFpOperands *op) {
  return fp_from_int(ctx, op, fp64_write, fp64_from_ui32);
}

ExecResult exec_fcvt_s_d(ExecContext *ctx, const FpUnaryOperands *op) {
  return fp_unary(ctx, op, fp64_read, fp32_write, fp64_to_s);
}

ExecResult exec_fcvt_d_s(ExecContext *ctx, const FpUnaryOperands *op) {
  return fp_unary(ctx, op, fp32_read, fp64_write, fp64_from_s);
}

ExecResult exec_feq_d(ExecContext *ctx, const FpCompareOperands *op) {
  return fp_compare(ctx, op, fp64_read, fp64_eq);
}

ExecResult exec_fle_d(ExecContext *ctx, const FpCompareOperands *op) {
  return fp_compare(ctx, op, fp64_read, fp64_le);
}

ExecResult exec_flt_d(ExecContext *ctx, const FpCompareOperands *op) {
  return fp_compare(ctx, op, fp64_read, fp64_lt);
}

ExecResult exec_fmax_d(ExecContext *ctx, const FpPairOperands *op) {
  return fp64_minmax(ctx, op, FP_MAX);
}

ExecResult exec_fmin_d(ExecContext *ctx, const FpPairOperands *op) {
  return fp64_minmax(ctx, op, FP_MIN);
}

ExecResult exec_fmv_d_x(ExecContext *ctx, const GprToFpOperands *op) {
  return fp_fmv_from_gpr(ctx, op, fp64_write);
}

ExecResult exec_fmv_x_d(ExecContext *ctx, const FpToGprOperands *op) {
  return fp_fmv_to_gpr(ctx, op, fp64_read);
}

ExecResult exec_fsgnj_d(ExecContext *ctx, const FpPairOperands *op) {
  return fp_sign_inject_exec(ctx, op, fp64_read, fp64_write, FP64_SIGN_BIT,
                             false, false);
}

ExecResult exec_fsgnjn_d(ExecContext *ctx, const FpPairOperands *op) {
  return fp_sign_inject_exec(ctx, op, fp64_read, fp64_write, FP64_SIGN_BIT,
                             true, false);
}

ExecResult exec_fsgnjx_d(ExecContext *ctx, const FpPairOperands *op) {
  return fp_sign_inject_exec(ctx, op, fp64_read, fp64_write, FP64_SIGN_BIT,
                             false, true);
}
