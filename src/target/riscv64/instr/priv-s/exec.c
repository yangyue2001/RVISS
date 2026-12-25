/*
 * SPDX-FileCopyrightText: 2026 ECOS Team <ecos-all@ict.ac.cn>
 *
 * SPDX-License-Identifier: MulanPSL-2.0
 */

#include "instr/exec.h"

#include "cache.h"
#include "csr/priv-m/encoding.h"

#define INSTR DECLARE_EXEC
#include "priv-s.def"
#undef INSTR

TrapResult exec_sret(ExecContext *ctx) {
  CpuArchState *arch = &ctx->hart->arch;
  if (arch->priv < PRV_S ||
      (arch->priv == PRV_S && (arch->csr.mstatus & MSTATUS_TSR) != 0)) {
    return trap_exception(EXCP_ILLEGAL_INST, ctx->raw_instr);
  }

  word_t status = arch->csr.mstatus;
  const Priv previous = (status & MSTATUS_SPP) != 0 ? PRV_S : PRV_U;
  status = xret_restore_xie(status, MSTATUS_SIE, MSTATUS_SPIE);
  status &= ~(MSTATUS_SPP | MSTATUS_MPRV);
  arch->csr.mstatus = status;
  arch->priv = previous;
  ctx->next_pc = vaddr_from_bits(arch->csr.sepc);
  return trap_none();
}

TrapResult exec_sfence_vma(ExecContext *ctx) {
  CpuState *hart = ctx->hart;
  if (hart->arch.priv < PRV_S ||
      (hart->arch.priv == PRV_S &&
       (hart->arch.csr.mstatus & MSTATUS_TVM) != 0)) {
    return trap_exception(EXCP_ILLEGAL_INST, ctx->raw_instr);
  }
  /* SINVAL.VMA shares this path. Ignore address and ASID conservatively. */
  riscv_flush_translations(hart);
  return trap_none();
}
