/*
 * SPDX-FileCopyrightText: 2026 ECOS Team <ecos-all@ict.ac.cn>
 *
 * SPDX-License-Identifier: MulanPSL-2.0
 */

#include "instr/exec.h"
#include "access.h"
#include "encoding.h"

static inline word_t sign_extend_word32(uint32_t value) {
  return (word_t)(sword_t)(int32_t)value;
}

/* Keep arithmetic right shifts independent of the host signed-shift rule. */
static inline word_t arithmetic_shift_right64(word_t value, unsigned shamt) {
  if (shamt == 0)
    return value;

  word_t result = value >> shamt;
  if ((value >> 63) != 0)
    result |= UINT64_MAX << (64 - shamt);
  return result;
}

static inline uint32_t arithmetic_shift_right32(uint32_t value,
                                                unsigned shamt) {
  if (shamt == 0)
    return value;

  uint32_t result = value >> shamt;
  if ((value >> 31) != 0)
    result |= UINT32_MAX << (32 - shamt);
  return result;
}

static ExecResult redirect(ExecContext *ctx, vaddr_t target) {
  if (!vaddr_aligned(target, 2))
    return exec_trap(EXCP_INST_ADDR_MIS, vaddr_bits(target));
  ctx->next_pc = target;
  return exec_ok();
}

static inline ExecResult exec_branch(ExecContext *ctx, const BOperands *op,
                                     bool taken) {
  if (!taken)
    return exec_ok();
  return redirect(ctx, vaddr_add(ctx->pc, op->offset));
}

static inline Exception ecall_exception(const CpuState *hart) {
  switch (hart->priv) {
  case PRV_U:
    return EXCP_U_ECALL;
  case PRV_S:
    return EXCP_S_ECALL;
  case PRV_M:
    return EXCP_M_ECALL;
  default:
    panic("invalid ECALL privilege %u", (unsigned)hart->priv);
  }
}
/* ================= U-type: LUI / AUIPC ================= */
ExecResult exec_lui(ExecContext *ctx, const UOperands *op) {
  gpr_write(ctx->hart, op->rd, op->imm);
  return exec_ok();
}

ExecResult exec_auipc(ExecContext *ctx, const UOperands *op) {
  gpr_write(ctx->hart, op->rd, vaddr_bits(vaddr_add(ctx->pc, op->imm)));
  return exec_ok();
}

/* ================= Unconditional jumps: JAL / JALR ================= */
ExecResult exec_jal(ExecContext *ctx, const JOperands *op) {
  const vaddr_t target = vaddr_add(ctx->pc, op->offset);
  if (!vaddr_aligned(target, 2))
    return exec_trap(EXCP_INST_ADDR_MIS, vaddr_bits(target));
  gpr_write(ctx->hart, op->rd, vaddr_bits(ctx->next_pc));
  ctx->next_pc = target;
  return exec_ok();
}

ExecResult exec_jalr(ExecContext *ctx, const IOperands *op) {
  /* With IALIGN=16, clearing bit 0 guarantees an aligned target. */
  const vaddr_t target =
      vaddr_from_bits((gpr_read(ctx->hart, op->rs1) + op->imm) & ~UINT64_C(1));
  gpr_write(ctx->hart, op->rd, vaddr_bits(ctx->next_pc));
  ctx->next_pc = target;
  return exec_ok();
}

/* ================= Conditional branches ================= */
ExecResult exec_beq(ExecContext *ctx, const BOperands *op) {
  return exec_branch(
      ctx, op, gpr_read(ctx->hart, op->rs1) == gpr_read(ctx->hart, op->rs2));
}

ExecResult exec_bne(ExecContext *ctx, const BOperands *op) {
  return exec_branch(
      ctx, op, gpr_read(ctx->hart, op->rs1) != gpr_read(ctx->hart, op->rs2));
}

ExecResult exec_blt(ExecContext *ctx, const BOperands *op) {
  return exec_branch(ctx, op,
                     (sword_t)gpr_read(ctx->hart, op->rs1) <
                         (sword_t)gpr_read(ctx->hart, op->rs2));
}

ExecResult exec_bge(ExecContext *ctx, const BOperands *op) {
  return exec_branch(ctx, op,
                     (sword_t)gpr_read(ctx->hart, op->rs1) >=
                         (sword_t)gpr_read(ctx->hart, op->rs2));
}

ExecResult exec_bltu(ExecContext *ctx, const BOperands *op) {
  return exec_branch(
      ctx, op, gpr_read(ctx->hart, op->rs1) < gpr_read(ctx->hart, op->rs2));
}

ExecResult exec_bgeu(ExecContext *ctx, const BOperands *op) {
  return exec_branch(
      ctx, op, gpr_read(ctx->hart, op->rs1) >= gpr_read(ctx->hart, op->rs2));
}

static ExecResult exec_load(ExecContext *ctx, const IOperands *op, int len,
                            word_t (*extend)(word_t)) {
  const vaddr_t addr = vaddr_from_bits(gpr_read(ctx->hart, op->rs1) + op->imm);
  const MemResult mem = riscv_load(ctx->hart, addr, (size_t)len);
  if (mem.exception)
    return exec_trap(mem.cause, mem.tval);
  gpr_write(ctx->hart, op->rd, extend(mem.data));
  return exec_ok();
}

static ExecResult exec_store(ExecContext *ctx, const SOperands *op, int len) {
  const vaddr_t addr = vaddr_from_bits(gpr_read(ctx->hart, op->rs1) + op->imm);
  ctx->hart->reservation_valid = false;
  const MemResult mem =
      riscv_store(ctx->hart, addr, (size_t)len, gpr_read(ctx->hart, op->rs2));
  if (mem.exception)
    return exec_trap(mem.cause, mem.tval);
  return exec_ok();
}

/* ================= load ================= */
ExecResult exec_lb(ExecContext *ctx, const IOperands *op) {
  return exec_load(ctx, op, 1, ext_s8);
}
ExecResult exec_lh(ExecContext *ctx, const IOperands *op) {
  return exec_load(ctx, op, 2, ext_s16);
}
ExecResult exec_lw(ExecContext *ctx, const IOperands *op) {
  return exec_load(ctx, op, 4, ext_s32);
}
ExecResult exec_ld(ExecContext *ctx, const IOperands *op) {
  return exec_load(ctx, op, 8, ext_none);
}
ExecResult exec_lbu(ExecContext *ctx, const IOperands *op) {
  return exec_load(ctx, op, 1, ext_u8);
}
ExecResult exec_lhu(ExecContext *ctx, const IOperands *op) {
  return exec_load(ctx, op, 2, ext_u16);
}
ExecResult exec_lwu(ExecContext *ctx, const IOperands *op) {
  return exec_load(ctx, op, 4, ext_u32);
}

/* ================= store ================= */
ExecResult exec_sb(ExecContext *ctx, const SOperands *op) {
  return exec_store(ctx, op, 1);
}
ExecResult exec_sh(ExecContext *ctx, const SOperands *op) {
  return exec_store(ctx, op, 2);
}
ExecResult exec_sw(ExecContext *ctx, const SOperands *op) {
  return exec_store(ctx, op, 4);
}
ExecResult exec_sd(ExecContext *ctx, const SOperands *op) {
  return exec_store(ctx, op, 8);
}

/* ================= Register-immediate operations ================= */
ExecResult exec_addi(ExecContext *ctx, const IOperands *op) {
  gpr_write(ctx->hart, op->rd, gpr_read(ctx->hart, op->rs1) + op->imm);
  return exec_ok();
}

ExecResult exec_slti(ExecContext *ctx, const IOperands *op) {
  const word_t result =
      (sword_t)gpr_read(ctx->hart, op->rs1) < (sword_t)op->imm;
  gpr_write(ctx->hart, op->rd, result);
  return exec_ok();
}

ExecResult exec_sltiu(ExecContext *ctx, const IOperands *op) {
  const word_t result = gpr_read(ctx->hart, op->rs1) < op->imm;
  gpr_write(ctx->hart, op->rd, result);
  return exec_ok();
}

ExecResult exec_xori(ExecContext *ctx, const IOperands *op) {
  gpr_write(ctx->hart, op->rd, gpr_read(ctx->hart, op->rs1) ^ op->imm);
  return exec_ok();
}

ExecResult exec_ori(ExecContext *ctx, const IOperands *op) {
  gpr_write(ctx->hart, op->rd, gpr_read(ctx->hart, op->rs1) | op->imm);
  return exec_ok();
}

ExecResult exec_andi(ExecContext *ctx, const IOperands *op) {
  gpr_write(ctx->hart, op->rd, gpr_read(ctx->hart, op->rs1) & op->imm);
  return exec_ok();
}

/* RV64: ADDIW follows ADDI. */
ExecResult exec_addiw(ExecContext *ctx, const IOperands *op) {
  uint32_t result = (uint32_t)gpr_read(ctx->hart, op->rs1) + (uint32_t)op->imm;
  gpr_write(ctx->hart, op->rd, sign_extend_word32(result));
  return exec_ok();
}

/* RV64 immediate shifts (SLLI, SRLI, SRAI) use a 6-bit shift amount. */
ExecResult exec_slli(ExecContext *ctx, const ShiftOperands *op) {
  gpr_write(ctx->hart, op->rd, gpr_read(ctx->hart, op->rs1) << op->shamt);
  return exec_ok();
}

ExecResult exec_srli(ExecContext *ctx, const ShiftOperands *op) {
  gpr_write(ctx->hart, op->rd, gpr_read(ctx->hart, op->rs1) >> op->shamt);
  return exec_ok();
}

ExecResult exec_srai(ExecContext *ctx, const ShiftOperands *op) {
  gpr_write(ctx->hart, op->rd,
            arithmetic_shift_right64(gpr_read(ctx->hart, op->rs1), op->shamt));
  return exec_ok();
}

/* RV64 word shifts use a 5-bit immediate. */
ExecResult exec_slliw(ExecContext *ctx, const ShiftOperands *op) {
  const uint32_t result = (uint32_t)gpr_read(ctx->hart, op->rs1) << op->shamt;
  gpr_write(ctx->hart, op->rd, sign_extend_word32(result));
  return exec_ok();
}

ExecResult exec_srliw(ExecContext *ctx, const ShiftOperands *op) {
  const uint32_t result = (uint32_t)gpr_read(ctx->hart, op->rs1) >> op->shamt;
  gpr_write(ctx->hart, op->rd, sign_extend_word32(result));
  return exec_ok();
}

ExecResult exec_sraiw(ExecContext *ctx, const ShiftOperands *op) {
  const uint32_t result = arithmetic_shift_right32(
      (uint32_t)gpr_read(ctx->hart, op->rs1), op->shamt);
  gpr_write(ctx->hart, op->rd, sign_extend_word32(result));
  return exec_ok();
}

/* ================= Register-register operations ================= */
ExecResult exec_add(ExecContext *ctx, const ROperands *op) {
  gpr_write(ctx->hart, op->rd,
            gpr_read(ctx->hart, op->rs1) + gpr_read(ctx->hart, op->rs2));
  return exec_ok();
}

ExecResult exec_sub(ExecContext *ctx, const ROperands *op) {
  gpr_write(ctx->hart, op->rd,
            gpr_read(ctx->hart, op->rs1) - gpr_read(ctx->hart, op->rs2));
  return exec_ok();
}

ExecResult exec_sll(ExecContext *ctx, const ROperands *op) {
  const unsigned shamt = (unsigned)gpr_read(ctx->hart, op->rs2) & 0x3fU;
  gpr_write(ctx->hart, op->rd, gpr_read(ctx->hart, op->rs1) << shamt);
  return exec_ok();
}

ExecResult exec_slt(ExecContext *ctx, const ROperands *op) {
  const word_t result = (sword_t)gpr_read(ctx->hart, op->rs1) <
                        (sword_t)gpr_read(ctx->hart, op->rs2);
  gpr_write(ctx->hart, op->rd, result);
  return exec_ok();
}

ExecResult exec_sltu(ExecContext *ctx, const ROperands *op) {
  const word_t result =
      gpr_read(ctx->hart, op->rs1) < gpr_read(ctx->hart, op->rs2);
  gpr_write(ctx->hart, op->rd, result);
  return exec_ok();
}

ExecResult exec_xor(ExecContext *ctx, const ROperands *op) {
  gpr_write(ctx->hart, op->rd,
            gpr_read(ctx->hart, op->rs1) ^ gpr_read(ctx->hart, op->rs2));
  return exec_ok();
}

ExecResult exec_srl(ExecContext *ctx, const ROperands *op) {
  const unsigned shamt = (unsigned)gpr_read(ctx->hart, op->rs2) & 0x3fU;
  gpr_write(ctx->hart, op->rd, gpr_read(ctx->hart, op->rs1) >> shamt);
  return exec_ok();
}

ExecResult exec_sra(ExecContext *ctx, const ROperands *op) {
  const unsigned shamt = (unsigned)gpr_read(ctx->hart, op->rs2) & 0x3fU;
  gpr_write(ctx->hart, op->rd,
            arithmetic_shift_right64(gpr_read(ctx->hart, op->rs1), shamt));
  return exec_ok();
}

ExecResult exec_or(ExecContext *ctx, const ROperands *op) {
  gpr_write(ctx->hart, op->rd,
            gpr_read(ctx->hart, op->rs1) | gpr_read(ctx->hart, op->rs2));
  return exec_ok();
}

ExecResult exec_and(ExecContext *ctx, const ROperands *op) {
  gpr_write(ctx->hart, op->rd,
            gpr_read(ctx->hart, op->rs1) & gpr_read(ctx->hart, op->rs2));
  return exec_ok();
}

/* RV64 word operations */
ExecResult exec_addw(ExecContext *ctx, const ROperands *op) {
  uint32_t result = (uint32_t)gpr_read(ctx->hart, op->rs1) +
                    (uint32_t)gpr_read(ctx->hart, op->rs2);
  gpr_write(ctx->hart, op->rd, sign_extend_word32(result));
  return exec_ok();
}

ExecResult exec_subw(ExecContext *ctx, const ROperands *op) {
  const uint32_t result = (uint32_t)gpr_read(ctx->hart, op->rs1) -
                          (uint32_t)gpr_read(ctx->hart, op->rs2);
  gpr_write(ctx->hart, op->rd, sign_extend_word32(result));
  return exec_ok();
}

ExecResult exec_sllw(ExecContext *ctx, const ROperands *op) {
  const unsigned shamt = (unsigned)gpr_read(ctx->hart, op->rs2) & 0x1fU;
  const uint32_t result = (uint32_t)gpr_read(ctx->hart, op->rs1) << shamt;
  gpr_write(ctx->hart, op->rd, sign_extend_word32(result));
  return exec_ok();
}

ExecResult exec_srlw(ExecContext *ctx, const ROperands *op) {
  const unsigned shamt = (unsigned)gpr_read(ctx->hart, op->rs2) & 0x1fU;
  const uint32_t result = (uint32_t)gpr_read(ctx->hart, op->rs1) >> shamt;
  gpr_write(ctx->hart, op->rd, sign_extend_word32(result));
  return exec_ok();
}

ExecResult exec_sraw(ExecContext *ctx, const ROperands *op) {
  const unsigned shamt = (unsigned)gpr_read(ctx->hart, op->rs2) & 0x1fU;
  const uint32_t result =
      arithmetic_shift_right32((uint32_t)gpr_read(ctx->hart, op->rs1), shamt);
  gpr_write(ctx->hart, op->rd, sign_extend_word32(result));
  return exec_ok();
}

/* ================= Memory ordering ================= */
ExecResult exec_fence(ExecContext *ctx) {
  (void)ctx;
  return exec_ok();
}

ExecResult exec_fence_tso(ExecContext *ctx) {
  (void)ctx;
  return exec_ok();
}

/* PAUSE uses a FENCE encoding (funct3=000, opcode=0001111). */
ExecResult exec_pause(ExecContext *ctx) {
  (void)ctx;
  return exec_ok();
}

/* ================= Environment calls ================= */
ExecResult exec_ecall(ExecContext *ctx) {
  return exec_trap(ecall_exception(ctx->hart), 0);
}

ExecResult exec_ebreak(ExecContext *ctx) {
  return exec_trap(EXCP_BREAKPOINT, vaddr_bits(ctx->pc));
}
