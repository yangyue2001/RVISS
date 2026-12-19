/*
 * SPDX-FileCopyrightText: 2026 ECOS Team <ecos-all@ict.ac.cn>
 *
 * SPDX-License-Identifier: MulanPSL-2.0
 */

#include "instr/exec.h"
#include "access.h"
#include "csr/priv-m/encoding.h"
#include <autoconf.h>

#define INSTR DECLARE_EXEC
#include "cbo.def"
#undef INSTR

static ExecResult cbo(ExecContext *ctx, const BaseOperands *op, word_t enable) {
  CpuState *hart = ctx->hart;
  /* Check the executing mode before applying MPRV to the memory access.
   * CBIE=01 (flush) and 11 (invalidate) coincide without a data cache. */
  if ((hart->priv != PRV_M && !(hart->csr.menvcfg & enable)) ||
      (hart->priv == PRV_U && !(hart->csr.senvcfg & enable)))
    return exec_trap(EXCP_ILLEGAL_INST, ctx->raw_instr);

  const vaddr_t addr = vaddr_from_bits(gpr_read(hart, op->rs1));
  const vaddr_t base =
      vaddr_from_bits(vaddr_bits(addr) & ~(word_t)(CPU_CACHE_BLOCK_BYTES - 1));
  /* Valid writable PTEs and PMP entries also allow reads. Management
   * checks read permission (A, not D) without reading the block. */
  const bool zero = enable == ENVCFG_CBZE;
  const MemAccessType type = zero ? kMemWrite : kMemRead;
  MemTarget target;
  const MemResult check =
      riscv_access_prepare(hart, base, CPU_CACHE_BLOCK_BYTES, type,
                           zero ? kRamOnly : kAllowMmio, &target);
  if (check.exception) {
    /* All CBO faults report a store cause and the original rs1 address. */
    const Exception cause = check.cause == mem_page_fault(type)
                                ? EXCP_STORE_AMO_PAGE_FAULT
                                : EXCP_STORE_AMO_ACCESS_FAULT;
    return exec_trap(cause, vaddr_bits(addr));
  }
  if (zero) {
    static const uint8_t zeros[CPU_CACHE_BLOCK_BYTES] = {0};
    if (!riscv_store_target(hart, &target, zeros))
      return exec_trap(EXCP_STORE_AMO_ACCESS_FAULT, vaddr_bits(addr));
  }
  return exec_ok();
}

#ifdef CONFIG_RV_ZICBOM
ExecResult exec_cbo_inval(ExecContext *ctx, const BaseOperands *op) {
  return cbo(ctx, op, ENVCFG_CBIE);
}

ExecResult exec_cbo_clean_flush(ExecContext *ctx, const BaseOperands *op) {
  return cbo(ctx, op, ENVCFG_CBCFE);
}
#endif

#ifdef CONFIG_RV_ZICBOZ
ExecResult exec_cbo_zero(ExecContext *ctx, const BaseOperands *op) {
  return cbo(ctx, op, ENVCFG_CBZE);
}
#endif
