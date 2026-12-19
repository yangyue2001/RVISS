/*
 * SPDX-FileCopyrightText: 2026 ECOS Team <ecos-all@ict.ac.cn>
 *
 * SPDX-License-Identifier: MulanPSL-2.0
 */

#include <autoconf.h>
#include <common.h>
#include <cpu/cpu.h>
#include <cpu/interrupt.h>

#include "csr/priv-m/encoding.h"
#include "trap.h"

word_t cpu_read_mip(const CpuState *hart) {
  word_t mip = hart->csr.mip;
#ifdef CONFIG_RV_SSTC
  if (hart->csr.menvcfg & MENVCFG_STCE) {
    mip &= ~MIP_STIP;
    if (hart->inputs.time >= hart->csr.stimecmp)
      mip |= MIP_STIP;
  }
#endif
  if (hart->inputs.msip)
    mip |= MIP_MSIP;
  if (hart->inputs.mtip)
    mip |= MIP_MTIP;
  if (hart->inputs.meip)
    mip |= MIP_MEIP;
  if (hart->inputs.seip)
    mip |= MIP_SEIP;
  return mip;
}

/* Check all M-mode targets before applying priorities to S-mode targets. */
static const int intr_priority[] = {
    INT_MEI,   INT_MSI, INT_MTI, INT_SEI, INT_SSI, INT_STI,
#ifdef CONFIG_RV_SSCOFPMF
    INT_LCOFI,
#endif
};

word_t riscv_query_intr(const CpuState *hart) {
  const word_t pending =
      cpu_read_mip(hart) & hart->csr.mie; // Enabled pending interrupts
  word_t eligible = 0;
  if (hart->priv < PRV_M ||
      (hart->priv == PRV_M && (hart->csr.mstatus & MSTATUS_MIE))) // M-mode
    eligible = pending & ~hart->csr.mideleg;

  if (!eligible &&
      (hart->priv < PRV_S ||
       (hart->priv == PRV_S && (hart->csr.mstatus & MSTATUS_SIE)))) // S-mode
    eligible = pending & hart->csr.mideleg;

  for (size_t i = 0; i < ARRLEN(intr_priority); i++) {
    const int line = intr_priority[i];
    if (eligible & (1ull << line))
      return MCAUSE_INTERRUPT | (word_t)line;
  }

  return 0;
}

bool riscv_wait_resume(const CpuState *hart) {
  return (cpu_read_mip(hart) & hart->csr.mie) != 0;
}
