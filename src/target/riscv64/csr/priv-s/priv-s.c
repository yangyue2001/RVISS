/*
 * SPDX-FileCopyrightText: 2026 ECOS Team <ecos-all@ict.ac.cn>
 *
 * SPDX-License-Identifier: MulanPSL-2.0
 */

#include "priv-s.h"

#include "cache.h"
#include "csr/priv-m/encoding.h"
#include "mmu.h"
#include <cpu/interrupt.h>

word_t csr_read_sie(const CpuState *hart, const CsrDesc *csr) {
  return csr_stored_value(&hart->arch.csr, csr) & hart->arch.csr.mideleg &
         csr->read_mask;
}

/* Show only delegated interrupts, including the effective SEIP value. */
word_t csr_read_sip(const CpuState *hart, const CsrDesc *csr) {
  return cpu_read_mip(hart) & hart->arch.csr.mideleg & csr->read_mask;
}

/* sie and sip can only change writable bits delegated to S-mode. */
void csr_write_delegated(CpuState *hart, const CsrDesc *csr, word_t value) {
  word_t *storage = csr_storage(&hart->arch.csr, csr);
  const word_t mask = hart->arch.csr.mideleg & csr->write_mask;
  *storage = (*storage & ~mask) | (value & mask);
}

bool csr_check_satp(const CpuArchState *arch, const CsrDesc *csr) {
  (void)csr;
  return !(arch->priv == PRV_S && (arch->csr.mstatus & MSTATUS_TVM) != 0);
}

void csr_write_satp(CpuState *hart, const CsrDesc *csr, word_t value) {
  (void)csr;
  const int levels = satp_paging_levels(value);
  /* Ignore the entire write for unsupported MODEs, preserving ASID and root
   * PPN. */
  if (levels < 0)
    return;
  hart->arch.csr.satp = levels == 0 ? 0 : value;
  riscv_flush_translations(hart);
}
