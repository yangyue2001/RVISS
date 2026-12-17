/*
 * SPDX-FileCopyrightText: 2026 ECOS Team <ecos-all@ict.ac.cn>
 *
 * SPDX-License-Identifier: MulanPSL-2.0
 */

#include "instr/exec.h"
#include <cpu/csr_list.h>

#include "csr.h"

typedef enum { CSR_WRITE, CSR_SET, CSR_CLEAR } CsrOperation;

/* CSRRS/CSRRC write based on the source register number, not its value. */
static ExecResult csr_access(ExecContext *ctx, uint16_t addr, uint8_t rd,
                             CsrOperation operation, word_t src, bool has_src) {
  const bool do_read = operation != CSR_WRITE || rd != 0;
  const bool do_write = operation == CSR_WRITE || has_src;

  if ((do_read && !csr_accessible(ctx->hart->priv, addr, false)) ||
      (do_write && !csr_accessible(ctx->hart->priv, addr, true))) {
    return exec_trap(EXCP_ILLEGAL_INST, ctx->raw_instr);
  }

  word_t old = 0;
  if (do_read && !csr_read(ctx->hart, addr, &old)) {
    return exec_trap(EXCP_ILLEGAL_INST, ctx->raw_instr);
  }

  if (do_write) {
    /* External SEIP contributes to rd but not to the set/clear writeback. */
    const word_t base = addr == CSR_MIP ? ctx->hart->csr.mip : old;
    word_t value = src;
    if (operation == CSR_SET)
      value = base | src;
    if (operation == CSR_CLEAR)
      value = base & ~src;
    if (!csr_write(ctx->hart, addr, value)) {
      return exec_trap(EXCP_ILLEGAL_INST, ctx->raw_instr);
    }
  }

  if (do_read)
    gpr_write(ctx->hart, rd, old);
  return exec_ok();
}

ExecResult exec_csrrw(ExecContext *ctx, const CsrRegOperands *op) {
  return csr_access(ctx, op->addr, op->rd, CSR_WRITE,
                    gpr_read(ctx->hart, op->rs1), true);
}
ExecResult exec_csrrs(ExecContext *ctx, const CsrRegOperands *op) {
  return csr_access(ctx, op->addr, op->rd, CSR_SET,
                    gpr_read(ctx->hart, op->rs1), op->rs1 != 0);
}
ExecResult exec_csrrc(ExecContext *ctx, const CsrRegOperands *op) {
  return csr_access(ctx, op->addr, op->rd, CSR_CLEAR,
                    gpr_read(ctx->hart, op->rs1), op->rs1 != 0);
}
ExecResult exec_csrrwi(ExecContext *ctx, const CsrImmOperands *op) {
  return csr_access(ctx, op->addr, op->rd, CSR_WRITE, op->uimm, true);
}
ExecResult exec_csrrsi(ExecContext *ctx, const CsrImmOperands *op) {
  return csr_access(ctx, op->addr, op->rd, CSR_SET, op->uimm, op->uimm != 0);
}
ExecResult exec_csrrci(ExecContext *ctx, const CsrImmOperands *op) {
  return csr_access(ctx, op->addr, op->rd, CSR_CLEAR, op->uimm, op->uimm != 0);
}
