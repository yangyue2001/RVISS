/*
 * SPDX-FileCopyrightText: 2026 ECOS Team <ecos-all@ict.ac.cn>
 *
 * SPDX-License-Identifier: MulanPSL-2.0
 */

#ifndef RVISS_RISCV64_FP_EXEC_COMMON_H
#define RVISS_RISCV64_FP_EXEC_COMMON_H

#include "access.h"
#include "csr/f/encoding.h"
#include "exec_types.h"
#include "fp_state.h"
#include "operand_types.h"
#include "softfloat.h"

#define FP32_MANT_BITS 23u
#define FP32_EXP_BITS 8u
#define FP32_BITS (FP32_MANT_BITS + FP32_EXP_BITS + 1u)
#define FP64_MANT_BITS 52u
#define FP64_EXP_BITS 11u

typedef enum {
  FP_CLASS_NEG_INF = 0,
  FP_CLASS_NEG_NORMAL = 1,
  FP_CLASS_NEG_SUBNORMAL = 2,
  FP_CLASS_NEG_ZERO = 3,
  FP_CLASS_POS_ZERO = 4,
  FP_CLASS_POS_SUBNORMAL = 5,
  FP_CLASS_POS_NORMAL = 6,
  FP_CLASS_POS_INF = 7,
  FP_CLASS_SNAN = 8,
  FP_CLASS_QNAN = 9
} FpClass;

typedef word_t (*FpRawRead)(const CpuArchState *arch, uint8_t reg);
typedef void (*FpRawWrite)(CpuArchState *arch, uint8_t reg, word_t value);
typedef word_t (*FpRawUnaryOp)(word_t value);
typedef word_t (*FpRawBinaryOp)(word_t lhs, word_t rhs);
typedef word_t (*FpRawTernaryOp)(word_t lhs, word_t rhs, word_t third);
typedef bool (*FpRawCompareOp)(word_t lhs, word_t rhs);
typedef word_t (*FpRawToIntOp)(word_t value, uint_fast8_t rm, bool exact);
typedef word_t (*FpRawFromIntOp)(word_t value);
typedef enum { FP_MIN, FP_MAX, FP_MINM, FP_MAXM } FpMinMaxOp;
typedef word_t (*FpRawClassifyOp)(word_t value);

static inline word_t fp_low_mask(unsigned bits) {
  if (bits >= sizeof(word_t) * 8)
    return ~(word_t)0;
  return ((word_t)1 << bits) - 1;
}

static inline word_t fp_sign_bit(unsigned mant_bits, unsigned exp_bits) {
  return (word_t)1 << (mant_bits + exp_bits);
}

static inline word_t fp_exp_mask(unsigned mant_bits, unsigned exp_bits) {
  return fp_low_mask(exp_bits) << mant_bits;
}

static inline word_t fp_mant_mask(unsigned mant_bits) {
  return fp_low_mask(mant_bits);
}

static inline word_t fp_quiet_bit(unsigned mant_bits) {
  return (word_t)1 << (mant_bits - 1);
}

static inline word_t fp_canonical_nan(unsigned mant_bits, unsigned exp_bits) {
  return fp_exp_mask(mant_bits, exp_bits) | fp_quiet_bit(mant_bits);
}

#define FP32_SIGN_BIT fp_sign_bit(FP32_MANT_BITS, FP32_EXP_BITS)
#define FP64_SIGN_BIT fp_sign_bit(FP64_MANT_BITS, FP64_EXP_BITS)

static inline TrapResult fp_illegal(ExecContext *ctx) {
  return trap_exception(EXCP_ILLEGAL_INST, ctx->raw_instr);
}

static inline void fp_begin(void) { softfloat_exceptionFlags = 0; }

/* Only instructions with an rm operand consult the rounding mode. */
static inline bool fp_prepare_rounding(ExecContext *ctx, FpRoundingMode mode) {
  if (!fp_enabled(&ctx->hart->arch.csr))
    return false;

  unsigned rm = (unsigned)mode;
  if (rm == (unsigned)kDyn)
    rm = fp_frm(&ctx->hart->arch.csr);
  if (rm > (unsigned)kRmm)
    return false;

  softfloat_roundingMode = (uint_fast8_t)rm;
  softfloat_detectTininess = softfloat_tininess_afterRounding;
  fp_begin();
  return true;
}

static inline void fp_finish(ExecContext *ctx, bool writes_fpr) {
  const uint_fast8_t flags =
      (uint_fast8_t)(softfloat_exceptionFlags & FCSR_FFLAGS);
  if (flags != 0)
    ctx->hart->arch.csr.fcsr |= flags;
  if (writes_fpr || flags != 0)
    fp_mark_dirty(&ctx->hart->arch.csr);
  softfloat_exceptionFlags = 0;
}

static inline word_t fp32_read(const CpuArchState *arch, uint8_t rs) {
  const word_t value = arch->fpr[rs];
  if ((value >> FP32_BITS) != fp_low_mask(FP32_BITS)) {
    return fp_canonical_nan(FP32_MANT_BITS, FP32_EXP_BITS);
  }
  return (uint32_t)value;
}

static inline void fp32_write(CpuArchState *arch, uint8_t rd, word_t value) {
  arch->fpr[rd] = ~fp_low_mask(FP32_BITS) | (word_t)(uint32_t)value;
}

static inline word_t fp64_read(const CpuArchState *arch, uint8_t rs) {
  return arch->fpr[rs];
}

static inline void fp64_write(CpuArchState *arch, uint8_t rd, word_t value) {
  arch->fpr[rd] = value;
}

static inline TrapResult fp_load(ExecContext *ctx, const FpLoadOperands *op,
                                 size_t len, FpRawWrite write) {
  CpuState *hart = ctx->hart;
  if (!fp_enabled(&hart->arch.csr))
    return fp_illegal(ctx);
  const vaddr_t addr = vaddr_from_bits(gpr_read(hart, op->rs1) + op->imm);
  const MemResult mem = riscv_load(hart, addr, len);
  if (mem.exception)
    return trap_exception(mem.cause, mem.tval);
  write(&hart->arch, op->fd, mem.data);
  fp_mark_dirty(&hart->arch.csr);
  return trap_none();
}

static inline TrapResult fp_store(ExecContext *ctx, const FpStoreOperands *op,
                                  size_t len) {
  CpuState *hart = ctx->hart;
  if (!fp_enabled(&hart->arch.csr))
    return fp_illegal(ctx);
  const vaddr_t addr = vaddr_from_bits(gpr_read(hart, op->rs1) + op->imm);
  /* Transfer the low bytes verbatim, without a NaN-boxing check. */
  const MemResult mem = riscv_store(hart, addr, len, hart->arch.fpr[op->fs2]);
  return mem.exception ? trap_exception(mem.cause, mem.tval) : trap_none();
}

static inline bool fp_is_nan(word_t bits, unsigned mant_bits,
                             unsigned exp_bits) {
  const word_t exp_mask = fp_exp_mask(mant_bits, exp_bits);
  return (bits & exp_mask) == exp_mask && (bits & fp_mant_mask(mant_bits)) != 0;
}

static inline bool fp_is_snan(word_t bits, unsigned mant_bits,
                              unsigned exp_bits) {
  return fp_is_nan(bits, mant_bits, exp_bits) &&
         (bits & fp_quiet_bit(mant_bits)) == 0;
}

static inline word_t fp_class_bit(FpClass cls) { return (word_t)1 << cls; }

static inline word_t fp_classify_bits(word_t bits, unsigned mant_bits,
                                      unsigned exp_bits) {
  const word_t exp_max = fp_low_mask(exp_bits);
  const bool sign = (bits & fp_sign_bit(mant_bits, exp_bits)) != 0;
  const word_t exponent = (bits >> mant_bits) & exp_max;
  const word_t fraction = bits & fp_mant_mask(mant_bits);

  if (exponent == exp_max) {
    if (fraction != 0) {
      const FpClass cls =
          fp_is_snan(bits, mant_bits, exp_bits) ? FP_CLASS_SNAN : FP_CLASS_QNAN;
      return fp_class_bit(cls);
    }
    return fp_class_bit(sign ? FP_CLASS_NEG_INF : FP_CLASS_POS_INF);
  }
  if (exponent == 0) {
    if (fraction != 0) {
      return fp_class_bit(sign ? FP_CLASS_NEG_SUBNORMAL
                               : FP_CLASS_POS_SUBNORMAL);
    }
    return fp_class_bit(sign ? FP_CLASS_NEG_ZERO : FP_CLASS_POS_ZERO);
  }
  return fp_class_bit(sign ? FP_CLASS_NEG_NORMAL : FP_CLASS_POS_NORMAL);
}

static inline word_t fp_minmax_bits(word_t lhs, word_t rhs, FpMinMaxOp op,
                                    unsigned mant_bits, unsigned exp_bits,
                                    FpRawCompareOp less) {
  const word_t sign_bit = fp_sign_bit(mant_bits, exp_bits);
  const bool lhs_nan = fp_is_nan(lhs, mant_bits, exp_bits);
  const bool rhs_nan = fp_is_nan(rhs, mant_bits, exp_bits);

  if (fp_is_snan(lhs, mant_bits, exp_bits) ||
      fp_is_snan(rhs, mant_bits, exp_bits)) {
    softfloat_exceptionFlags |= softfloat_flag_invalid;
  }
  if (lhs_nan || rhs_nan) {
    if (op == FP_MINM || op == FP_MAXM || (lhs_nan && rhs_nan))
      return fp_canonical_nan(mant_bits, exp_bits);
    return lhs_nan ? rhs : lhs;
  }
  const bool max = op == FP_MAX || op == FP_MAXM;

  /* RISC-V selects -0 for min and +0 for max. */
  if ((lhs & ~sign_bit) == 0 && (rhs & ~sign_bit) == 0) {
    return max ? lhs & rhs : lhs | rhs;
  }

  const bool lhs_less = less(lhs, rhs);
  return max ? (lhs_less ? rhs : lhs) : (lhs_less ? lhs : rhs);
}

static inline TrapResult fp_binary(ExecContext *ctx, const FpBinaryOperands *op,
                                   FpRawRead read, FpRawWrite write,
                                   FpRawBinaryOp operation) {
  if (!fp_prepare_rounding(ctx, op->rm))
    return fp_illegal(ctx);

  const word_t lhs = read(&ctx->hart->arch, op->fs1);
  const word_t rhs = read(&ctx->hart->arch, op->fs2);
  write(&ctx->hart->arch, op->fd, operation(lhs, rhs));
  fp_finish(ctx, true);
  return trap_none();
}

static inline TrapResult fp_unary(ExecContext *ctx, const FpUnaryOperands *op,
                                  FpRawRead read, FpRawWrite write,
                                  FpRawUnaryOp operation) {
  if (!fp_prepare_rounding(ctx, op->rm))
    return fp_illegal(ctx);

  const word_t value = read(&ctx->hart->arch, op->fs1);
  write(&ctx->hart->arch, op->fd, operation(value));
  fp_finish(ctx, true);
  return trap_none();
}

static inline TrapResult fp_fma(ExecContext *ctx, const FpFmaOperands *op,
                                FpRawRead read, FpRawWrite write,
                                FpRawTernaryOp operation, word_t sign_bit,
                                bool negate_product, bool negate_addend) {
  if (!fp_prepare_rounding(ctx, op->rm))
    return fp_illegal(ctx);

  word_t lhs = read(&ctx->hart->arch, op->fs1);
  const word_t rhs = read(&ctx->hart->arch, op->fs2);
  word_t addend = read(&ctx->hart->arch, op->fs3);
  if (negate_product)
    lhs ^= sign_bit;
  if (negate_addend)
    addend ^= sign_bit;
  write(&ctx->hart->arch, op->fd, operation(lhs, rhs, addend));
  fp_finish(ctx, true);
  return trap_none();
}

static inline TrapResult fp_compare(ExecContext *ctx,
                                    const FpCompareOperands *op, FpRawRead read,
                                    FpRawCompareOp operation) {
  if (!fp_enabled(&ctx->hart->arch.csr))
    return fp_illegal(ctx);

  fp_begin();
  const word_t lhs = read(&ctx->hart->arch, op->fs1);
  const word_t rhs = read(&ctx->hart->arch, op->fs2);
  gpr_write(ctx->hart, op->rd, operation(lhs, rhs) ? 1 : 0);
  fp_finish(ctx, false);
  return trap_none();
}

static inline TrapResult fp_to_int(ExecContext *ctx, const FpToIntOperands *op,
                                   FpRawRead read, FpRawToIntOp operation,
                                   bool word_result) {
  if (!fp_prepare_rounding(ctx, op->rm))
    return fp_illegal(ctx);

  const word_t value =
      operation(read(&ctx->hart->arch, op->fs1), softfloat_roundingMode, true);
  word_t result = value;
  if (word_result)
    result = (word_t)(sword_t)(int32_t)(uint32_t)value;
  gpr_write(ctx->hart, op->rd, result);
  fp_finish(ctx, false);
  return trap_none();
}

static inline TrapResult fp_from_int(ExecContext *ctx,
                                     const IntToFpOperands *op,
                                     FpRawWrite write,
                                     FpRawFromIntOp operation) {
  if (!fp_prepare_rounding(ctx, op->rm))
    return fp_illegal(ctx);

  const word_t value = gpr_read(ctx->hart, op->rs1);
  write(&ctx->hart->arch, op->fd, operation(value));
  fp_finish(ctx, true);
  return trap_none();
}

static inline TrapResult fp_minmax(ExecContext *ctx, const FpPairOperands *op,
                                   FpRawRead read, FpRawWrite write,
                                   unsigned mant_bits, unsigned exp_bits,
                                   FpRawCompareOp less, FpMinMaxOp kind) {
  if (!fp_enabled(&ctx->hart->arch.csr))
    return fp_illegal(ctx);

  fp_begin();
  const word_t lhs = read(&ctx->hart->arch, op->fs1);
  const word_t rhs = read(&ctx->hart->arch, op->fs2);
  write(&ctx->hart->arch, op->fd,
        fp_minmax_bits(lhs, rhs, kind, mant_bits, exp_bits, less));
  fp_finish(ctx, true);
  return trap_none();
}

static inline bool fp32_less(word_t lhs, word_t rhs) {
  return f32_lt_quiet((float32_t){(uint32_t)lhs}, (float32_t){(uint32_t)rhs});
}

static inline TrapResult fp32_minmax(ExecContext *ctx, const FpPairOperands *op,
                                     FpMinMaxOp kind) {
  return fp_minmax(ctx, op, fp32_read, fp32_write, FP32_MANT_BITS,
                   FP32_EXP_BITS, fp32_less, kind);
}

static inline bool fp64_less(word_t lhs, word_t rhs) {
  return f64_lt_quiet((float64_t){lhs}, (float64_t){rhs});
}

static inline TrapResult fp64_minmax(ExecContext *ctx, const FpPairOperands *op,
                                     FpMinMaxOp kind) {
  return fp_minmax(ctx, op, fp64_read, fp64_write, FP64_MANT_BITS,
                   FP64_EXP_BITS, fp64_less, kind);
}

static inline TrapResult fp_classify(ExecContext *ctx,
                                     const FpToGprOperands *op, FpRawRead read,
                                     FpRawClassifyOp operation) {
  if (!fp_enabled(&ctx->hart->arch.csr))
    return fp_illegal(ctx);

  const word_t value = read(&ctx->hart->arch, op->fs1);
  gpr_write(ctx->hart, op->rd, operation(value));
  return trap_none();
}

static inline word_t fp_sign_inject(word_t lhs, word_t rhs, word_t sign_bit,
                                    bool negate, bool xor_sign) {
  const word_t selected = xor_sign ? lhs ^ rhs : negate ? ~rhs : rhs;
  return (lhs & ~sign_bit) | (selected & sign_bit);
}

static inline TrapResult
fp_fmv_to_gpr(ExecContext *ctx, const FpToGprOperands *op, FpRawRead read) {
  if (!fp_enabled(&ctx->hart->arch.csr))
    return fp_illegal(ctx);
  gpr_write(ctx->hart, op->rd, read(&ctx->hart->arch, op->fs1));
  return trap_none();
}

static inline TrapResult
fp_fmv_from_gpr(ExecContext *ctx, const GprToFpOperands *op, FpRawWrite write) {
  if (!fp_enabled(&ctx->hart->arch.csr))
    return fp_illegal(ctx);
  write(&ctx->hart->arch, op->fd, gpr_read(ctx->hart, op->rs1));
  fp_mark_dirty(&ctx->hart->arch.csr);
  return trap_none();
}

static inline TrapResult fp_sign_inject_exec(ExecContext *ctx,
                                             const FpPairOperands *op,
                                             FpRawRead read, FpRawWrite write,
                                             word_t sign_bit, bool negate,
                                             bool xor_sign) {
  if (!fp_enabled(&ctx->hart->arch.csr))
    return fp_illegal(ctx);
  const word_t lhs = read(&ctx->hart->arch, op->fs1);
  const word_t rhs = read(&ctx->hart->arch, op->fs2);
  write(&ctx->hart->arch, op->fd,
        fp_sign_inject(lhs, rhs, sign_bit, negate, xor_sign));
  fp_mark_dirty(&ctx->hart->arch.csr);
  return trap_none();
}

#endif /* RVISS_RISCV64_FP_EXEC_COMMON_H */
