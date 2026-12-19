/*
 * SPDX-FileCopyrightText: 2026 ECOS Team <ecos-all@ict.ac.cn>
 *
 * SPDX-License-Identifier: MulanPSL-2.0
 */

#include "instr/exec.h"
#include "access.h"

#include "encoding.h"

#define INSTR DECLARE_EXEC
#include "zacas.def"
#undef INSTR

static ExecResult amocas(ExecContext *ctx, const ROperands *op, int len) {
  const uint8_t rd = op->rd, rs2 = op->rs2;
  const bool pair = len == 16;
  if (pair && ((rd | rs2) & 1))
    return exec_trap(EXCP_ILLEGAL_INST, ctx->raw_instr);

  const vaddr_t addr = vaddr_from_bits(gpr_read(ctx->hart, op->rs1));
  MemTarget target;
  const MemResult check = riscv_access_prepare(ctx->hart, addr, (size_t)len,
                                               kMemWrite, kAmo, &target);
  if (check.exception)
    return exec_trap(check.cause, check.tval);
  uint8_t bytes[2 * sizeof(word_t)];
  if (!mem_target_read(&target, bytes))
    return exec_trap(EXCP_STORE_AMO_ACCESS_FAULT, vaddr_bits(addr));

  const size_t low_len = pair ? sizeof(word_t) : (size_t)len;
  const word_t low = load_le_word(bytes, low_len);
  const word_t high = pair ? load_le_word(bytes + low_len, sizeof(word_t)) : 0;
  word_t compare = gpr_read(ctx->hart, rd);
  if (len == 4)
    compare = (uint32_t)compare;
  const word_t compare_high = pair && rd ? gpr_read(ctx->hart, rd + 1) : 0;
  if (low == compare && high == compare_high) {
    store_le_word(bytes, low_len, gpr_read(ctx->hart, rs2));
    if (pair) {
      const word_t swap_high = rs2 ? gpr_read(ctx->hart, rs2 + 1) : 0;
      store_le_word(bytes + low_len, sizeof(word_t), swap_high);
    }
    if (!riscv_store_target(ctx->hart, &target, bytes))
      return exec_trap(EXCP_STORE_AMO_ACCESS_FAULT, vaddr_bits(addr));
  }
  gpr_write(ctx->hart, rd, amo_sext(low, len));
  if (pair && rd)
    gpr_write(ctx->hart, rd + 1, high);
  return exec_ok();
}

ExecResult exec_amocas_w(ExecContext *ctx, const ROperands *op) {
  return amocas(ctx, op, 4);
}
ExecResult exec_amocas_d(ExecContext *ctx, const ROperands *op) {
  return amocas(ctx, op, 8);
}
ExecResult exec_amocas_q(ExecContext *ctx, const ROperands *op) {
  return amocas(ctx, op, 16);
}
