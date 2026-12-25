/*
 * SPDX-FileCopyrightText: 2026 ECOS Team <ecos-all@ict.ac.cn>
 *
 * SPDX-License-Identifier: MulanPSL-2.0
 */

#include "zicntr.h"

#include "csr/addr.h"

bool csr_check_counter(const CpuArchState *arch, const CsrDesc *csr) {
  if (arch->priv >= PRV_M)
    return true;
  const unsigned index = (unsigned)(csr->addr - CSR_cycle);
  const word_t bit = 1ull << index;
  if ((arch->csr.mcounteren & bit) == 0)
    return false;
  if (arch->priv == PRV_U && (arch->csr.scounteren & bit) == 0)
    return false;
  return true;
}

word_t csr_read_time(const CpuState *hart, const CsrDesc *csr) {
  (void)csr;
  return hart->inputs.time;
}
