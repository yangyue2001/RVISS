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

static void update_hpm_mask(CpuState *hart, unsigned index) {
  const word_t value = hart->arch.csr.hpm.event[index];
  const uint32_t bit = UINT32_C(1) << (index + CPU_HPM_FIRST);
  static const Priv modes[] = {PRV_M, PRV_S, PRV_U};
  for (size_t i = 0; i < ARRLEN(modes); i++) {
    bool active = (value & HPM_INSTRET) != 0;
#ifdef CONFIG_RV_SSCOFPMF
    active = active && !csr_hpm_inhibited(value, modes[i]);
#endif
    uint32_t *mask = &hart->runtime.hpm_active[modes[i]];
    *mask = (*mask & ~bit) | (active ? bit : 0);
  }
}

void csr_rebuild_hpm(CpuState *hart) {
  for (unsigned i = 0; i < ARRLEN(hart->runtime.hpm_active); ++i)
    hart->runtime.hpm_active[i] = 0;
  for (unsigned i = 0; i < CPU_HPM_COUNT; ++i)
    update_hpm_mask(hart, i);
}

void csr_write_hpmevent(CpuState *hart, const CsrDesc *csr, word_t value) {
  /* Only event 1 (retired instruction) exists. Unsupported events stop. */
  if (BITS(value, 55, 0) != HPM_INSTRET)
    value &= ~HPM_INSTRET;
  csr_default_write(&hart->arch.csr, csr, value);
  update_hpm_mask(hart, csr->addr - CSR_mhpmevent3);
}

void csr_count_hpm(CsrState *csr, uint32_t active) {
  HpmState *hpm = &csr->hpm;
  for (; active; active &= active - 1) {
    const unsigned i = __builtin_ctz(active) - CPU_HPM_FIRST;
    hpm->counter[i]++;
#ifdef CONFIG_RV_SSCOFPMF
    if (!hpm->counter[i])
      csr_hpm_overflow(csr, i);
#endif
  }
}
