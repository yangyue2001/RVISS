/*
 * SPDX-FileCopyrightText: 2026 ECOS Team <ecos-all@ict.ac.cn>
 *
 * SPDX-License-Identifier: MulanPSL-2.0
 */

#include "instr/exec.h"
#include "trap.h"

#include "csr/priv-m/encoding.h"

#define INSTR DECLARE_EXEC
#include "priv-m.def"
#undef INSTR

TrapResult exec_mret(ExecContext *ctx) {
  CpuArchState *arch = &ctx->hart->arch;
  if (arch->priv != PRV_M)
    return trap_exception(EXCP_ILLEGAL_INST, ctx->raw_instr);

  word_t status = arch->csr.mstatus;
  const Priv previous = (Priv)BITS(status, MSTATUS_MPP_HIGH, MSTATUS_MPP_LOW);
  status = xret_restore_xie(status, MSTATUS_MIE, MSTATUS_MPIE);
  status = (status & ~MSTATUS_MPP) | MSTATUS_MPP_U;
  if (previous != PRV_M)
    status &= ~MSTATUS_MPRV;
  arch->csr.mstatus = status;
  arch->priv = previous;
  ctx->next_pc = vaddr_from_bits(arch->csr.mepc);
  return trap_none();
}

TrapResult exec_wfi(ExecContext *ctx) {
  CpuState *hart = ctx->hart;
  if (hart->arch.priv == PRV_U ||
      (hart->arch.priv != PRV_M &&
       (hart->arch.csr.mstatus & MSTATUS_TW) != 0)) {
    return trap_exception(EXCP_ILLEGAL_INST, ctx->raw_instr);
  }
  /* Skip the wait if an enabled IRQ is pending, regardless of MIE/SIE. */
  if (!riscv_pending_intr(hart))
    hart->wfi_sleep = true;
  return trap_none();
}
