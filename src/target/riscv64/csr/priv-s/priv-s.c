/*
 * SPDX-FileCopyrightText: 2026 ECOS Team <ecos-all@ict.ac.cn>
 *
 * SPDX-License-Identifier: MulanPSL-2.0
 */

#include "priv-s.h"
#include <autoconf.h>

#include "mmu.h"
#include <cpu/interrupt.h>

#define SCAUSE_EXC_MASK MEDELEG_MASK
#define SCAUSE_INTR_MASK MIDELEG_MASK

void csr_write_scause(CpuState *hart, const CsrDesc *csr, word_t value) {
  csr_write_cause(hart, csr, value, SCAUSE_EXC_MASK, SCAUSE_INTR_MASK);
}

/* mideleg further restricts the bits allowed by the static mask. */
word_t csr_read_sie(CpuState *hart, const CsrDesc *csr) {
  return hart->csr.mie & hart->csr.mideleg & csr->read_mask;
}

/* sie exposes only the delegated bits of mie. */
void csr_write_sie(CpuState *hart, const CsrDesc *csr, word_t value) {
  const word_t mask = hart->csr.mideleg & csr->write_mask;
  hart->csr.mie = (hart->csr.mie & ~mask) | (value & mask);
}

/* Show only delegated interrupts, including the effective SEIP value. */
word_t csr_read_sip(CpuState *hart, const CsrDesc *csr) {
  return cpu_read_mip(hart) & hart->csr.mideleg & csr->read_mask;
}

void csr_write_sip(CpuState *hart, const CsrDesc *csr, word_t value) {
  const word_t mask = hart->csr.mideleg & csr->write_mask;
  hart->csr.mip = (hart->csr.mip & ~mask) | (value & mask);
}

#ifdef CONFIG_RV_SSTC
bool csr_check_stimecmp(const CpuState *hart, const CsrDesc *csr) {
  (void)csr;
  return hart->priv == PRV_M || ((hart->csr.menvcfg & MENVCFG_STCE) &&
                                 (hart->csr.mcounteren & MCOUNTEREN_TM));
}
#endif

bool csr_check_satp(const CpuState *hart, const CsrDesc *csr) {
  (void)csr;
  return !(hart->priv == PRV_S && (hart->csr.mstatus & MSTATUS_TVM) != 0);
}

void csr_write_satp(CpuState *hart, const CsrDesc *csr, word_t value) {
  (void)csr;
  const int levels = satp_paging_levels(value);
  /* Ignore the entire write for unsupported MODEs, preserving ASID and root
   * PPN. */
  if (levels < 0)
    return;
  hart->csr.satp = levels == 0 ? 0 : value;
}
