/*
 * SPDX-FileCopyrightText: 2026 ECOS Team <ecos-all@ict.ac.cn>
 *
 * SPDX-License-Identifier: MulanPSL-2.0
 */

#include "instr/exec.h"
#include "instr/fp/exec_common.h"

#define INSTR DECLARE_EXEC
#include "zfa.def"
#undef INSTR

/* FLI uses rs1 as a table index. Only the high 16 bits of either format
 * are nonzero; index 1 denotes the minimum normal of the selected format. */
static const struct {
  uint16_t single;
  uint16_t double_precision;
} fli_constants[32] = {
    {0xbf80, 0xbff0}, /* -1 */
    {0x0080, 0x0010}, /* min */
    {0x3780, 0x3ef0}, /* 2^-16 */
    {0x3800, 0x3f00}, /* 2^-15 */
    {0x3b80, 0x3f70}, /* 2^-8 */
    {0x3c00, 0x3f80}, /* 2^-7 */
    {0x3d80, 0x3fb0}, /* 1/16 */
    {0x3e00, 0x3fc0}, /* 1/8 */
    {0x3e80, 0x3fd0}, /* 1/4 */
    {0x3ea0, 0x3fd4}, /* 5/16 */
    {0x3ec0, 0x3fd8}, /* 3/8 */
    {0x3ee0, 0x3fdc}, /* 7/16 */
    {0x3f00, 0x3fe0}, /* 1/2 */
    {0x3f20, 0x3fe4}, /* 5/8 */
    {0x3f40, 0x3fe8}, /* 3/4 */
    {0x3f60, 0x3fec}, /* 7/8 */
    {0x3f80, 0x3ff0}, /* 1 */
    {0x3fa0, 0x3ff4}, /* 1.25 */
    {0x3fc0, 0x3ff8}, /* 1.5 */
    {0x3fe0, 0x3ffc}, /* 1.75 */
    {0x4000, 0x4000}, /* 2 */
    {0x4020, 0x4004}, /* 2.5 */
    {0x4040, 0x4008}, /* 3 */
    {0x4080, 0x4010}, /* 4 */
    {0x4100, 0x4020}, /* 8 */
    {0x4180, 0x4030}, /* 16 */
    {0x4300, 0x4060}, /* 128 */
    {0x4380, 0x4070}, /* 256 */
    {0x4700, 0x40e0}, /* 2^15 */
    {0x4780, 0x40f0}, /* 2^16 */
    {0x7f80, 0x7ff0}, /* +inf */
    {0x7fc0, 0x7ff8}, /* canonical NaN */
};

TrapResult exec_fli_s(ExecContext *ctx, const FpImmOperands *op) {
  if (!fp_enabled(&ctx->hart->arch.csr))
    return fp_illegal(ctx);
  word_t bits = (word_t)fli_constants[op->index].single << 16;
  fp32_write(&ctx->hart->arch, op->fd, bits);
  fp_mark_dirty(&ctx->hart->arch.csr);
  return trap_none();
}

TrapResult exec_fli_d(ExecContext *ctx, const FpImmOperands *op) {
  if (!fp_enabled(&ctx->hart->arch.csr))
    return fp_illegal(ctx);
  word_t bits = (word_t)fli_constants[op->index].double_precision << 48;
  fp64_write(&ctx->hart->arch, op->fd, bits);
  fp_mark_dirty(&ctx->hart->arch.csr);
  return trap_none();
}

TrapResult exec_fminm_s(ExecContext *ctx, const FpPairOperands *op) {
  return fp32_minmax(ctx, op, FP_MINM);
}
TrapResult exec_fmaxm_s(ExecContext *ctx, const FpPairOperands *op) {
  return fp32_minmax(ctx, op, FP_MAXM);
}
TrapResult exec_fminm_d(ExecContext *ctx, const FpPairOperands *op) {
  return fp64_minmax(ctx, op, FP_MINM);
}
TrapResult exec_fmaxm_d(ExecContext *ctx, const FpPairOperands *op) {
  return fp64_minmax(ctx, op, FP_MAXM);
}

static bool fp32_le_quiet(word_t lhs, word_t rhs) {
  return f32_le_quiet((float32_t){(uint32_t)lhs}, (float32_t){(uint32_t)rhs});
}

static bool fp64_le_quiet(word_t lhs, word_t rhs) {
  return f64_le_quiet((float64_t){lhs}, (float64_t){rhs});
}

TrapResult exec_fleq_s(ExecContext *ctx, const FpCompareOperands *op) {
  return fp_compare(ctx, op, fp32_read, fp32_le_quiet);
}

TrapResult exec_fleq_d(ExecContext *ctx, const FpCompareOperands *op) {
  return fp_compare(ctx, op, fp64_read, fp64_le_quiet);
}

TrapResult exec_fltq_s(ExecContext *ctx, const FpCompareOperands *op) {
  return fp_compare(ctx, op, fp32_read, fp32_less);
}

TrapResult exec_fltq_d(ExecContext *ctx, const FpCompareOperands *op) {
  return fp_compare(ctx, op, fp64_read, fp64_less);
}

static word_t round_s(word_t bits) {
  return f32_roundToInt((float32_t){(uint32_t)bits}, softfloat_roundingMode,
                        false)
      .v;
}

static word_t roundnx_s(word_t bits) {
  return f32_roundToInt((float32_t){(uint32_t)bits}, softfloat_roundingMode,
                        true)
      .v;
}

static word_t round_d(word_t bits) {
  return f64_roundToInt((float64_t){bits}, softfloat_roundingMode, false).v;
}

static word_t roundnx_d(word_t bits) {
  return f64_roundToInt((float64_t){bits}, softfloat_roundingMode, true).v;
}

TrapResult exec_fround_s(ExecContext *ctx, const FpUnaryOperands *op) {
  return fp_unary(ctx, op, fp32_read, fp32_write, round_s);
}

TrapResult exec_froundnx_s(ExecContext *ctx, const FpUnaryOperands *op) {
  return fp_unary(ctx, op, fp32_read, fp32_write, roundnx_s);
}

TrapResult exec_fround_d(ExecContext *ctx, const FpUnaryOperands *op) {
  return fp_unary(ctx, op, fp64_read, fp64_write, round_d);
}

TrapResult exec_froundnx_d(ExecContext *ctx, const FpUnaryOperands *op) {
  return fp_unary(ctx, op, fp64_read, fp64_write, roundnx_d);
}

static word_t fcvtmod_w_d(word_t bits, uint_fast8_t rm, bool exact) {
  /* FCVT.W.D with RTZ gives exactly the required flags. Only its saturated
   * result needs replacing when the truncated value is out of range. */
  int_fast32_t result = f64_to_i32((float64_t){bits}, rm, exact);
  if (!(softfloat_exceptionFlags & softfloat_flag_invalid))
    return (word_t)result;

  int exponent = (int)BITS(bits, 62, 52) - 1023;
  if (exponent >= 52 + 32)
    return 0; /* multiple of 2^32, infinity or NaN */
  uint64_t significand = (UINT64_C(1) << 52) | BITS(bits, 51, 0);
  uint32_t low = exponent >= 52 ? (uint32_t)(significand << (exponent - 52))
                                : (uint32_t)(significand >> (52 - exponent));
  return (bits & FP64_SIGN_BIT) ? (uint32_t)(0u - low) : low;
}

TrapResult exec_fcvtmod_w_d(ExecContext *ctx, const FpToGprOperands *op) {
  /* FCVTMOD.W.D always rounds toward zero (RTZ). */
  const FpToIntOperands conversion = {.rd = op->rd, .fs1 = op->fs1, .rm = kRtz};
  return fp_to_int(ctx, &conversion, fp64_read, fcvtmod_w_d, true);
}
