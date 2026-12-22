/*
 * SPDX-FileCopyrightText: 2026 ECOS Team <ecos-all@ict.ac.cn>
 *
 * SPDX-License-Identifier: MulanPSL-2.0
 */

#include "instr/exec.h"

#include "csr/priv-m/encoding.h"

#define INSTR DECLARE_EXEC
#include "priv-s.def"
#undef INSTR

TrapResult exec_sret(ExecContext *ctx) {
  CpuState *hart = ctx->hart;
  if (hart->priv < PRV_S ||
      (hart->priv == PRV_S && (hart->csr.mstatus & MSTATUS_TSR) != 0)) {
    return trap_exception(EXCP_ILLEGAL_INST, ctx->raw_instr);
  }

  word_t status = hart->csr.mstatus;
  const Priv previous = (status & MSTATUS_SPP) != 0 ? PRV_S : PRV_U;
  status = xret_restore_xie(status, MSTATUS_SIE, MSTATUS_SPIE);
  status &= ~(MSTATUS_SPP | MSTATUS_MPRV);
  hart->csr.mstatus = status;
  hart->priv = previous;
  ctx->next_pc = vaddr_from_bits(hart->csr.sepc);
  ctx->recheck_irq = true;
  return trap_none();
}

TrapResult exec_sfence_vma(ExecContext *ctx) {
  const CpuState *hart = ctx->hart;
  if (hart->priv < PRV_S ||
      (hart->priv == PRV_S && (hart->csr.mstatus & MSTATUS_TVM) != 0)) {
    return trap_exception(EXCP_ILLEGAL_INST, ctx->raw_instr);
  }
  /* Each access walks the page tables, so there is no cache to invalidate. */
  return trap_none();
}
