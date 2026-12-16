/*
 * SPDX-FileCopyrightText: 2026 ECOS Team <ecos-all@ict.ac.cn>
 *
 * SPDX-License-Identifier: MulanPSL-2.0
 */

#include "instr/exec.h"

#include "csr/priv-m/encoding.h"

ExecResult exec_sret(ExecContext* ctx) {
  CpuState* hart = ctx->hart;
  if (hart->priv < PRV_S ||
      (hart->priv == PRV_S && (hart->csr.mstatus & MSTATUS_TSR) != 0)) {
    return exec_trap(EXCP_ILLEGAL_INST, ctx->raw_instr);
  }

  word_t status = hart->csr.mstatus;
  const Priv previous = (status & MSTATUS_SPP) != 0 ? PRV_S : PRV_U;
  status = xret_restore_xie(status, MSTATUS_SIE, MSTATUS_SPIE);
  status &= ~(MSTATUS_SPP | MSTATUS_MPRV);
  hart->csr.mstatus = status;
  hart->priv = previous;
  ctx->next_pc = vaddr_from_bits(hart->csr.sepc);
  return exec_ok();
}

ExecResult exec_sfence_vma(ExecContext* ctx) {
  const CpuState* hart = ctx->hart;
  if (hart->priv < PRV_S ||
      (hart->priv == PRV_S && (hart->csr.mstatus & MSTATUS_TVM) != 0)) {
    return exec_trap(EXCP_ILLEGAL_INST, ctx->raw_instr);
  }
  /* 页表每次访问都重新走，没有需要失效的缓存。 */
  return exec_ok();
}

/* 解释器按程序顺序访问内存。Svinval 的两个排序指令只检查特权级。 */
ExecResult exec_sfence_w_inval(ExecContext* ctx) {
  if (ctx->hart->priv < PRV_S)
    return exec_trap(EXCP_ILLEGAL_INST, ctx->raw_instr);
  return exec_ok();
}

ExecResult exec_sinval_vma(ExecContext* ctx) { return exec_sfence_vma(ctx); }

ExecResult exec_sfence_inval_ir(ExecContext* ctx) {
  return exec_sfence_w_inval(ctx);
}
