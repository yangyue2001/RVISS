/*
 * SPDX-FileCopyrightText: 2026 ECOS Team <ecos-all@ict.ac.cn>
 *
 * SPDX-License-Identifier: MulanPSL-2.0
 */

#include "access.h"
#include "encoding.h"
#include "instr/exec.h"

#define INSTR DECLARE_EXEC
#include "zalrsc.def"
#undef INSTR

static inline ExecResult amo_lr(ExecContext *ctx, const UnaryOperands *op,
                                int len) {
  const vaddr_t addr = vaddr_from_bits(gpr_read(ctx->hart, op->rs1));
  MemTarget target;
  const MemResult check = riscv_access_prepare(ctx->hart, addr, (size_t)len,
                                               kMemRead, kRamOnly, &target);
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
  MemTarget target;
  const MemResult check = riscv_access_prepare(ctx->hart, addr, (size_t)len,
                                               kMemWrite, kRamOnly, &target);
  if (check.exception)
    return exec_trap(check.cause, check.tval);
  const bool reserved = reservation_match(ctx->hart, addr, len);
  if (reserved) {
    uint8_t bytes[sizeof(word_t)];
    store_le_word(bytes, len, gpr_read(ctx->hart, op->rs2));
    if (!riscv_store_target(ctx->hart, &target, bytes))
      return exec_trap(EXCP_STORE_AMO_ACCESS_FAULT, vaddr_bits(addr));
  } else {
    /* A completed SC consumes the reservation even when it returns failure. */
    reservation_clear(ctx->hart);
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
