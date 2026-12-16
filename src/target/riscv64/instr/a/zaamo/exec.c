/*
 * SPDX-FileCopyrightText: 2026 ECOS Team <ecos-all@ict.ac.cn>
 *
 * SPDX-License-Identifier: MulanPSL-2.0
 */

#include "instr/exec.h"
#include "access.h"

/* funct7[31:27]，和规范里的 AMO 操作码一致。 */
enum {
  AMO_ADD = 0,
  AMO_SWAP = 1,
  AMO_XOR = 4,
  AMO_OR = 8,
  AMO_AND = 12,
  AMO_MIN = 16,
  AMO_MAX = 20,
  AMO_MINU = 24,
  AMO_MAXU = 28
};

static inline word_t amo_sext(word_t value, int len) {
  if (len == 4) return (word_t)(sword_t)(int32_t)value;
  return value;
}

static word_t amo_value(unsigned op, int len, word_t old, word_t src) {
  const sword_t signed_old = (sword_t)amo_sext(old, len);
  const sword_t signed_src = (sword_t)amo_sext(src, len);
  switch (op) {
    case AMO_ADD:
      return old + src;
    case AMO_SWAP:
      return src;
    case AMO_XOR:
      return old ^ src;
    case AMO_OR:
      return old | src;
    case AMO_AND:
      return old & src;
    case AMO_MIN:
      return signed_old < signed_src ? old : src;
    case AMO_MAX:
      return signed_old > signed_src ? old : src;
    case AMO_MINU:
      return old < src ? old : src;
    case AMO_MAXU:
      return old > src ? old : src;
    default:
      panic("未知 AMO 操作 %u", op);
  }
}

static ExecResult amo_operate(ExecContext* ctx, const ROperands* op, int len,
                              unsigned operation) {
  const vaddr_t addr = vaddr_from_bits(gpr_read(ctx->hart, op->rs1));
  MemTarget target;
  reservation_clear(ctx->hart);
  MemResult check =
      riscv_vaddr_prepare(ctx->hart, addr, (size_t)len, kMemAmo,
                          riscv_effective_data_priv(ctx->hart), &target);
  if (check.exception) return exec_trap(check.cause, check.tval);

  uint8_t bytes[sizeof(word_t)];
  if (!mem_target_read(&target, bytes))
    return exec_trap(EXCP_STORE_AMO_ACCESS_FAULT, vaddr_bits(addr));
  const word_t old = load_le_word(bytes, len);
  const word_t src = len == 4 ? (uint32_t)gpr_read(ctx->hart, op->rs2)
                              : gpr_read(ctx->hart, op->rs2);
  store_le_word(bytes, len, amo_value(operation, len, old, src));
  if (!mem_target_write(&target, bytes))
    return exec_trap(EXCP_STORE_AMO_ACCESS_FAULT, vaddr_bits(addr));
  gpr_write(ctx->hart, op->rd, amo_sext(old, len));
  return exec_ok();
}

ExecResult exec_amoadd_w(ExecContext* ctx, const ROperands* op) {
  return amo_operate(ctx, op, 4, AMO_ADD);
}
ExecResult exec_amoadd_d(ExecContext* ctx, const ROperands* op) {
  return amo_operate(ctx, op, 8, AMO_ADD);
}
ExecResult exec_amoswap_w(ExecContext* ctx, const ROperands* op) {
  return amo_operate(ctx, op, 4, AMO_SWAP);
}
ExecResult exec_amoswap_d(ExecContext* ctx, const ROperands* op) {
  return amo_operate(ctx, op, 8, AMO_SWAP);
}
ExecResult exec_amoxor_w(ExecContext* ctx, const ROperands* op) {
  return amo_operate(ctx, op, 4, AMO_XOR);
}
ExecResult exec_amoxor_d(ExecContext* ctx, const ROperands* op) {
  return amo_operate(ctx, op, 8, AMO_XOR);
}
ExecResult exec_amoor_w(ExecContext* ctx, const ROperands* op) {
  return amo_operate(ctx, op, 4, AMO_OR);
}
ExecResult exec_amoor_d(ExecContext* ctx, const ROperands* op) {
  return amo_operate(ctx, op, 8, AMO_OR);
}
ExecResult exec_amoand_w(ExecContext* ctx, const ROperands* op) {
  return amo_operate(ctx, op, 4, AMO_AND);
}
ExecResult exec_amoand_d(ExecContext* ctx, const ROperands* op) {
  return amo_operate(ctx, op, 8, AMO_AND);
}
ExecResult exec_amomin_w(ExecContext* ctx, const ROperands* op) {
  return amo_operate(ctx, op, 4, AMO_MIN);
}
ExecResult exec_amomin_d(ExecContext* ctx, const ROperands* op) {
  return amo_operate(ctx, op, 8, AMO_MIN);
}
ExecResult exec_amomax_w(ExecContext* ctx, const ROperands* op) {
  return amo_operate(ctx, op, 4, AMO_MAX);
}
ExecResult exec_amomax_d(ExecContext* ctx, const ROperands* op) {
  return amo_operate(ctx, op, 8, AMO_MAX);
}
ExecResult exec_amominu_w(ExecContext* ctx, const ROperands* op) {
  return amo_operate(ctx, op, 4, AMO_MINU);
}
ExecResult exec_amominu_d(ExecContext* ctx, const ROperands* op) {
  return amo_operate(ctx, op, 8, AMO_MINU);
}
ExecResult exec_amomaxu_w(ExecContext* ctx, const ROperands* op) {
  return amo_operate(ctx, op, 4, AMO_MAXU);
}
ExecResult exec_amomaxu_d(ExecContext* ctx, const ROperands* op) {
  return amo_operate(ctx, op, 8, AMO_MAXU);
}
