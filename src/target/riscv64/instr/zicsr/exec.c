/*
 * SPDX-FileCopyrightText: 2026 ECOS Team <ecos-all@ict.ac.cn>
 *
 * SPDX-License-Identifier: MulanPSL-2.0
 */

#include "instr/exec.h"

#include "csr.h"
#include "csr/addr.h"

#define INSTR DECLARE_EXEC
#include "zicsr.def"
#undef INSTR

static ExecResult execute_csr(ExecContext *ctx, uint16_t addr, uint8_t rd,
                              CsrOp op, word_t src) {
  word_t old;
  if (!csr_access(ctx->hart, addr, op, src, &old))
    return exec_trap(EXCP_ILLEGAL_INST, ctx->raw_instr);
  /* Explicit CSR writes replace the retiring instruction's increment. */
  if (op != kCsrRead && addr >= CSR_mcycle && addr <= CSR_mhpmcounter31)
    ctx->count_mask &= ~(UINT32_C(1) << (addr - CSR_mcycle));
  if (op != kCsrWrite)
    gpr_write(ctx->hart, rd, old);
  return exec_ok();
}

ExecResult exec_csrrw(ExecContext *ctx, const CsrRegOperands *op) {
  return execute_csr(ctx, op->addr, op->rd, op->rd ? kCsrSwap : kCsrWrite,
                     gpr_read(ctx->hart, op->rs1));
}

/* A nonzero register number requests a write even when its value is zero. */
ExecResult exec_csrrs(ExecContext *ctx, const CsrRegOperands *op) {
  return execute_csr(ctx, op->addr, op->rd, op->rs1 ? kCsrSet : kCsrRead,
                     gpr_read(ctx->hart, op->rs1));
}

ExecResult exec_csrrc(ExecContext *ctx, const CsrRegOperands *op) {
  return execute_csr(ctx, op->addr, op->rd, op->rs1 ? kCsrClear : kCsrRead,
                     gpr_read(ctx->hart, op->rs1));
}

ExecResult exec_csrrwi(ExecContext *ctx, const CsrImmOperands *op) {
  return execute_csr(ctx, op->addr, op->rd, op->rd ? kCsrSwap : kCsrWrite,
                     op->uimm);
}

ExecResult exec_csrrsi(ExecContext *ctx, const CsrImmOperands *op) {
  return execute_csr(ctx, op->addr, op->rd, op->uimm ? kCsrSet : kCsrRead,
                     op->uimm);
}

ExecResult exec_csrrci(ExecContext *ctx, const CsrImmOperands *op) {
  return execute_csr(ctx, op->addr, op->rd, op->uimm ? kCsrClear : kCsrRead,
                     op->uimm);
}
