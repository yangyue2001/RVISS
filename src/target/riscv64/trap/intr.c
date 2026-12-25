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
  word_t mip = hart->arch.csr.mip;
#ifdef CONFIG_RV_SSTC
  if (hart->arch.csr.menvcfg & MENVCFG_STCE) {
    mip &= ~MIP_STIP;
    if (hart->inputs.time >= hart->arch.csr.stimecmp)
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

word_t riscv_query_intr(const CpuArchState *arch, word_t pending) {
  word_t eligible = 0;
  if (arch->priv < PRV_M ||
      (arch->priv == PRV_M && (arch->csr.mstatus & MSTATUS_MIE))) // M-mode
    eligible = pending & ~arch->csr.mideleg;

  if (!eligible &&
      (arch->priv < PRV_S ||
       (arch->priv == PRV_S && (arch->csr.mstatus & MSTATUS_SIE)))) // S-mode
    eligible = pending & arch->csr.mideleg;

  if (!eligible)
    return 0;

  for (size_t i = 0; i < ARRLEN(intr_priority); i++) {
    const int line = intr_priority[i];
    if (eligible & (1ull << line))
      return MCAUSE_INTERRUPT | (word_t)line;
  }

  return 0;
}
