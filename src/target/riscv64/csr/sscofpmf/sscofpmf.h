/*
 * SPDX-FileCopyrightText: 2026 ECOS Team <ecos-all@ict.ac.cn>
 *
 * SPDX-License-Identifier: MulanPSL-2.0
 */

#ifndef RVISS_RISCV64_CSR_SSCOFPMF_H
#define RVISS_RISCV64_CSR_SSCOFPMF_H

#include "csr/internal.h"

/* Sscofpmf fields of mhpmevent3-31. */
#define HPM_OF (1ull << 63)
#define HPM_MINH (1ull << 62)
#define HPM_SINH (1ull << 61)
#define HPM_UINH (1ull << 60)
#define SSCOFPMF_EVENT_MASK (HPM_OF | HPM_MINH | HPM_SINH | HPM_UINH)

static inline bool csr_hpm_inhibited(word_t event, Priv mode) {
  static const word_t inhibit[] = {
      [PRV_M] = HPM_MINH, [PRV_S] = HPM_SINH, [PRV_U] = HPM_UINH};
  return (event & inhibit[mode]) != 0;
}

void csr_hpm_overflow(CsrState *csr, unsigned index);
word_t csr_read_scountovf(const CpuState *hart, const CsrDesc *csr);

#endif
