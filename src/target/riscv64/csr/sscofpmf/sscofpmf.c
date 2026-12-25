/*
 * SPDX-FileCopyrightText: 2026 ECOS Team <ecos-all@ict.ac.cn>
 *
 * SPDX-License-Identifier: MulanPSL-2.0
 */

#include "sscofpmf.h"

#include "csr/priv-m/encoding.h"

void csr_hpm_overflow(CsrState *csr, unsigned index) {
  if (csr->hpm.event[index] & HPM_OF)
    return;
  csr->hpm.event[index] |= HPM_OF;
  csr->mip |= MIP_LCOFIP;
}

word_t csr_read_scountovf(const CpuState *hart, const CsrDesc *csr) {
  (void)csr;
  word_t flags = 0;
  for (unsigned i = 0; i < CPU_HPM_COUNT; i++)
    if (hart->arch.csr.hpm.event[i] & HPM_OF)
      flags |= 1ull << (i + CPU_HPM_FIRST);
  return hart->arch.priv == PRV_M ? flags : flags & hart->arch.csr.mcounteren;
}
