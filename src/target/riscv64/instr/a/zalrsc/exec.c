/*
 * SPDX-FileCopyrightText: 2026 ECOS Team <ecos-all@ict.ac.cn>
 *
 * SPDX-License-Identifier: MulanPSL-2.0
 */

#include "instr/exec.h"
#include "access.h"
#include "encoding.h"
#include "reservation.h"

#define INSTR DECLARE_EXEC
#include "zalrsc.def"
#undef INSTR

static inline TrapResult amo_lr(ExecContext *ctx, const UnaryOperands *op,
                                uint8_t len) {
  const vaddr_t addr = vaddr_from_bits(gpr_read(ctx->hart, op->rs1));
  MemTarget target;
  const TrapResult check =
      riscv_access_prepare(ctx->hart, addr, len, kMemRead, kRamOnly, &target);
  if (check.exception)
    return check;
  uint8_t bytes[sizeof(word_t)];
  if (!mem_target_read(&target, bytes))
    return trap_exception(EXCP_LOAD_ACCESS_FAULT, vaddr_bits(addr));
  reservation_set(&ctx->hart->reservation, mem_target_paddr(&target), len);
  gpr_write(ctx->hart, op->rd, amo_sext(load_le_word(bytes, len), len));
  return trap_none();
}

static inline TrapResult amo_sc(ExecContext *ctx, const ROperands *op,
                                uint8_t len) {
  const vaddr_t addr = vaddr_from_bits(gpr_read(ctx->hart, op->rs1));
  MemTarget target;
  const TrapResult check =
      riscv_access_prepare(ctx->hart, addr, len, kMemWrite, kRamOnly, &target);
  if (check.exception)
    return check;
  Reservation *res = &ctx->hart->reservation;
  const bool reserved = reservation_match(res, mem_target_paddr(&target), len);
  if (reserved) {
    uint8_t bytes[sizeof(word_t)];
    store_le_word(bytes, len, gpr_read(ctx->hart, op->rs2));
    if (!mem_target_write(&target, bytes))
      return trap_exception(EXCP_STORE_AMO_ACCESS_FAULT, vaddr_bits(addr));
  }
  /* A completed SC consumes the reservation even if it did not store. */
  reservation_clear(res);
  gpr_write(ctx->hart, op->rd, reserved ? 0 : 1);
  return trap_none();
}

TrapResult exec_lr_w(ExecContext *ctx, const UnaryOperands *op) {
  return amo_lr(ctx, op, 4);
}
TrapResult exec_lr_d(ExecContext *ctx, const UnaryOperands *op) {
  return amo_lr(ctx, op, 8);
}
TrapResult exec_sc_w(ExecContext *ctx, const ROperands *op) {
  return amo_sc(ctx, op, 4);
}
TrapResult exec_sc_d(ExecContext *ctx, const ROperands *op) {
  return amo_sc(ctx, op, 8);
}
