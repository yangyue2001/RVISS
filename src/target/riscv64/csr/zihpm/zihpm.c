/*
 * SPDX-FileCopyrightText: 2026 ECOS Team <ecos-all@ict.ac.cn>
 *
 * SPDX-License-Identifier: MulanPSL-2.0
 */

#include "zihpm.h"
#include <autoconf.h>

#include "csr.h"
#include "csr/addr.h"
#ifdef CONFIG_RV_SSCOFPMF
#include "csr/priv-m/encoding.h"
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
#ifdef CONFIG_RV_SSCOFPMF
  static const word_t inhibit[] = {HPM_MINH, HPM_SINH, HPM_UINH};
#endif
  for (size_t i = 0; i < ARRLEN(modes); i++) {
    bool active = (value & HPM_INSTRET) != 0;
#ifdef CONFIG_RV_SSCOFPMF
    active = active && !(value & inhibit[i]);
#endif
    uint32_t *mask = &hpm->active[modes[i]];
    *mask = (*mask & ~bit) | (active ? bit : 0);
  }
}

#ifdef CONFIG_RV_SSCOFPMF
word_t csr_read_scountovf(CpuState *hart, const CsrDesc *csr) {
  word_t flags = 0;
  for (unsigned i = 0; i < CPU_HPM_COUNT; i++)
    if (hart->csr.hpm.event[i] & HPM_OF)
      flags |= 1ull << (i + CPU_HPM_FIRST);
  return flags & (hart->priv == PRV_M ? csr->read_mask : hart->csr.mcounteren);
}
#endif

void csr_count_hpm(CpuState *hart, uint32_t active) {
  HpmState *hpm = &hart->csr.hpm;
  for (; active; active &= active - 1) {
    const unsigned i = __builtin_ctz(active) - CPU_HPM_FIRST;
    hpm->counter[i]++;
#ifdef CONFIG_RV_SSCOFPMF
    if (!hpm->counter[i] && !(hpm->event[i] & HPM_OF)) {
      hpm->event[i] |= HPM_OF;
      hart->csr.mip |= MIP_LCOFIP;
    }
#endif
  }
}
