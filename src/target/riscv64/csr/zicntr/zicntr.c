/*
 * SPDX-FileCopyrightText: 2026 ECOS Team <ecos-all@ict.ac.cn>
 *
 * SPDX-License-Identifier: MulanPSL-2.0
 */

#include "zicntr.h"
#include <autoconf.h>

#ifdef CONFIG_RV_ZICNTR
#include <cpu/csr_list.h>
#ifdef CONFIG_HAS_CLINT
#include <device/timer/clint.h>
#endif

bool csr_check_counter(CpuState* hart, const CsrDesc* csr, bool write) {
  (void)write;
  if (hart->priv >= PRV_M) return true;
  const unsigned index = (unsigned)(csr->addr - CSR_CYCLE);
  const word_t bit = 1ull << index;
  if ((hart->csr.mcounteren & bit) == 0) return false;
  if (hart->priv == PRV_U && (hart->csr.scounteren & bit) == 0) return false;
  return true;
}

word_t csr_read_time(CpuState* hart, const CsrDesc* csr) {
  (void)hart;
  (void)csr;
#ifdef CONFIG_HAS_CLINT
  return clint_mtime_now();
#else
  return 0;
#endif
}
#endif
