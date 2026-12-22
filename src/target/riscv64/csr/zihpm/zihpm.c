/*
 * SPDX-FileCopyrightText: 2026 ECOS Team <ecos-all@ict.ac.cn>
 *
 * SPDX-License-Identifier: MulanPSL-2.0
 */

#include "zihpm.h"
#include <autoconf.h>

#include "csr/addr.h"
#include "csr/counters.h"
#ifdef CONFIG_RV_SSCOFPMF
#include "csr/sscofpmf/sscofpmf.h"
#endif

void csr_write_hpmevent(CpuState *hart, const CsrDesc *csr, word_t value) {
  HpmState *hpm = &hart->csr.hpm;
  const unsigned index = csr->addr - CSR_mhpmevent3;
  const uint32_t bit = UINT32_C(1) << (index + CPU_HPM_FIRST);
  /* Only event 1 (retired instruction) exists. Unsupported events stop. */
  if (BITS(value, 55, 0) != HPM_INSTRET)
    value &= ~HPM_INSTRET;
  csr_default_write(hart, csr, value);

  static const Priv modes[] = {PRV_M, PRV_S, PRV_U};
  for (size_t i = 0; i < ARRLEN(modes); i++) {
    bool active = (value & HPM_INSTRET) != 0;
#ifdef CONFIG_RV_SSCOFPMF
    active = active && !csr_hpm_inhibited(value, modes[i]);
#endif
    uint32_t *mask = &hpm->active[modes[i]];
    *mask = (*mask & ~bit) | (active ? bit : 0);
  }
}

bool csr_count_hpm(CpuState *hart, uint32_t active) {
  const word_t old_mip = hart->csr.mip;
  HpmState *hpm = &hart->csr.hpm;
  for (; active; active &= active - 1) {
    const unsigned i = __builtin_ctz(active) - CPU_HPM_FIRST;
    hpm->counter[i]++;
#ifdef CONFIG_RV_SSCOFPMF
    if (!hpm->counter[i])
      csr_hpm_overflow(&hart->csr, i);
#endif
  }
  return hart->csr.mip != old_mip;
}
