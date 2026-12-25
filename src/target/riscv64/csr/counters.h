/*
 * SPDX-FileCopyrightText: 2026 ECOS Team <ecos-all@ict.ac.cn>
 *
 * SPDX-License-Identifier: MulanPSL-2.0
 */

#ifndef RVISS_RISCV64_CSR_COUNTERS_H
#define RVISS_RISCV64_CSR_COUNTERS_H

#include "addr.h"
#include "priv-m/encoding.h"
#include <autoconf.h>
#include <cpu/cpu.h>

#ifdef CONFIG_RV_ZIHPM
void csr_rebuild_hpm(CpuState *hart);
void csr_count_hpm(CsrState *csr, uint32_t active);
#endif

/* An explicit counter write replaces that instruction's increment. */
static inline uint32_t csr_counter_write_mask(uint16_t addr) {
  if (addr == CSR_mcycle)
    return MCOUNTINHIBIT_CY;
  if (addr == CSR_minstret)
    return MCOUNTINHIBIT_IR;
#ifdef CONFIG_RV_ZIHPM
  if (addr >= CSR_mhpmcounter3 && addr <= CSR_mhpmcounter31)
    return UINT32_C(1) << (addr - CSR_mcycle);
#endif
  return 0;
}

/* Sample enables and privilege before execution. Commit only on retirement. */
static inline uint32_t csr_counter_mask(const CpuState *hart) {
  const CpuArchState *arch = &hart->arch;
  uint32_t mask = MCOUNTINHIBIT_CY | MCOUNTINHIBIT_IR;
#ifdef CONFIG_RV_ZIHPM
  mask |= hart->runtime.hpm_active[arch->priv];
#endif
  return mask & ~(uint32_t)arch->csr.mcountinhibit;
}

static inline void csr_retire_counters(CsrState *csr, uint32_t mask) {
  if (mask & MCOUNTINHIBIT_CY)
    csr->mcycle++;
  if (mask & MCOUNTINHIBIT_IR)
    csr->minstret++;
#ifdef CONFIG_RV_ZIHPM
  const uint32_t hpm = mask & ~((1u << CPU_HPM_FIRST) - 1);
  if (hpm)
    csr_count_hpm(csr, hpm);
#endif
}

#endif
