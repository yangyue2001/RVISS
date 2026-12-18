/*
 * SPDX-FileCopyrightText: 2026 ECOS Team <ecos-all@ict.ac.cn>
 *
 * SPDX-License-Identifier: MulanPSL-2.0
 */

#include "instr/exec.h"
#include "access.h"

static inline word_t amo_sext(word_t value, int len) {
  if (len == 4)
    return (word_t)(sword_t)(int32_t)value;
  return value;
}

static inline void reservation_set(CpuState *hart, vaddr_t addr, int len) {
  hart->reservation_valid = true;
  hart->reservation_addr = addr;
  hart->reservation_len = (uint8_t)len;
}

static inline bool reservation_match(const CpuState *hart, vaddr_t addr,
                                     int len) {
  /* A different VA alias is allowed to fail its SC in the current model. */
  return hart->reservation_valid && vaddr_equal(hart->reservation_addr, addr) &&
         hart->reservation_len == (uint8_t)len;
}

static inline ExecResult amo_lr(ExecContext *ctx, const UnaryOperands *op,
                                int len) {
  const vaddr_t addr = vaddr_from_bits(gpr_read(ctx->hart, op->rs1));
  MemTarget target;
  MemResult check =
      riscv_atomic_prepare(ctx->hart, addr, (size_t)len, kMemRead, &target);
  if (check.exception)
    return exec_trap(check.cause, check.tval);
  uint8_t bytes[sizeof(word_t)];
  if (!mem_target_read(&target, bytes))
    return exec_trap(EXCP_LOAD_ACCESS_FAULT, vaddr_bits(addr));
  reservation_set(ctx->hart, addr, len);
  gpr_write(ctx->hart, op->rd, amo_sext(load_le_word(bytes, len), len));
  return exec_ok();
}

static inline ExecResult amo_sc(ExecContext *ctx, const ROperands *op,
                                int len) {
  const vaddr_t addr = vaddr_from_bits(gpr_read(ctx->hart, op->rs1));
  if (!vaddr_aligned(addr, (uint64_t)len)) {
    return exec_trap(EXCP_STORE_AMO_ADDR_MIS, vaddr_bits(addr));
  }
  const bool reserved = reservation_match(ctx->hart, addr, len);
  reservation_clear(ctx->hart);
  MemTarget target;
  MemResult check =
      riscv_atomic_prepare(ctx->hart, addr, (size_t)len, kMemWrite, &target);
  if (check.exception)
    return exec_trap(check.cause, check.tval);
  if (reserved) {
    uint8_t bytes[sizeof(word_t)];
    store_le_word(bytes, len, gpr_read(ctx->hart, op->rs2));
    if (!mem_target_write(&target, bytes))
      return exec_trap(EXCP_STORE_AMO_ACCESS_FAULT, vaddr_bits(addr));
  }
  gpr_write(ctx->hart, op->rd, reserved ? 0 : 1);
  return exec_ok();
}

ExecResult exec_lr_w(ExecContext *ctx, const UnaryOperands *op) {
  return amo_lr(ctx, op, 4);
}
ExecResult exec_lr_d(ExecContext *ctx, const UnaryOperands *op) {
  return amo_lr(ctx, op, 8);
}
ExecResult exec_sc_w(ExecContext *ctx, const ROperands *op) {
  return amo_sc(ctx, op, 4);
}
ExecResult exec_sc_d(ExecContext *ctx, const ROperands *op) {
  return amo_sc(ctx, op, 8);
}
