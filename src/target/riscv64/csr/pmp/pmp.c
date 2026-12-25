/*
 * SPDX-FileCopyrightText: 2026 ECOS Team <ecos-all@ict.ac.cn>
 *
 * SPDX-License-Identifier: MulanPSL-2.0
 */

#include "pmp.h"

#include "cache.h"
#include "csr/addr.h"
#include "local_include/pmp.h"
#include <autoconf.h>

enum { BITS_PER_BYTE = 8, PMP_CFG_BYTES = 8 };

/* RV64 pmpcfg CSRs are two addresses apart and pack eight entries each. */
static unsigned pmp_cfg_index(uint16_t addr) {
  Assert(addr >= CSR_pmpcfg0 && addr <= CSR_pmpcfg14 && !(addr & 1),
         "Invalid pmpcfg descriptor: 0x%x", addr);
  return (unsigned)(addr - CSR_pmpcfg0) / 2 * PMP_CFG_BYTES;
}

word_t csr_read_pmp(const CpuState *hart, const CsrDesc *csr) {
  const uint16_t addr = csr->addr;
  if (addr >= CSR_pmpaddr0) {
    unsigned index = (unsigned)(addr - CSR_pmpaddr0);
    if (index >= CPU_PMP_ENTRIES)
      return 0;
    const PmpState *pmp = &hart->arch.csr.pmp;
    return pmpaddr_view(pmp->pmpaddr[index], pmp->pmpcfg[index]);
  }
  unsigned first = pmp_cfg_index(addr);
  word_t value = 0;
  for (unsigned i = 0; i < PMP_CFG_BYTES && first + i < CPU_PMP_ENTRIES; i++) {
    value |= (word_t)hart->arch.csr.pmp.pmpcfg[first + i]
             << (BITS_PER_BYTE * i);
  }
  return value;
}

void csr_write_pmp(CpuState *hart, const CsrDesc *csr, word_t value) {
  PmpState *pmp = &hart->arch.csr.pmp;
  const uint16_t addr = csr->addr;
  if (addr >= CSR_pmpaddr0) {
    unsigned index = (unsigned)(addr - CSR_pmpaddr0);
    if (index >= CPU_PMP_ENTRIES || (pmp->pmpcfg[index] & PMP_LOCK) != 0)
      return;
    if (index + 1 < CPU_PMP_ENTRIES &&
        (pmp->pmpcfg[index + 1] & (PMP_LOCK | PMP_AMATCH)) ==
            (PMP_LOCK | PMP_AMATCH_TOR))
      return;
    /* Compare storage, not the mode-dependent read view. */
    value &= PMPADDR_ADDR_RV64;
    if (pmp->pmpaddr[index] == value)
      return;
    pmp->pmpaddr[index] = value;
  } else {
    const unsigned first = pmp_cfg_index(addr);
    const word_t keep = PMP_READ | PMP_WRITE | PMP_EXEC | PMP_AMATCH | PMP_LOCK;
    bool changed = false;
    for (unsigned i = 0; i < PMP_CFG_BYTES && first + i < CPU_PMP_ENTRIES;
         i++) {
      if ((pmp->pmpcfg[first + i] & PMP_LOCK) != 0)
        continue;
      uint8_t cfg = (uint8_t)((value >> (BITS_PER_BYTE * i)) & keep);
      if ((cfg & PMP_READ) == 0)
        cfg = (uint8_t)(cfg & ~PMP_WRITE);
      if (CONFIG_RV_PMP_GRANULARITY > PMP_NA4_BYTES &&
          (cfg & PMP_AMATCH) == PMP_AMATCH_NA4)
        cfg |= PMP_AMATCH_NAPOT;
      if (pmp->pmpcfg[first + i] != cfg) {
        pmp->pmpcfg[first + i] = cfg;
        changed = true;
      }
    }
    if (!changed)
      return;
  }
  riscv_pmp_rebuild(pmp, &hart->runtime.pmp);
  /* Cached walks and instructions can both bypass a changed PMP check. */
  riscv_flush_translations(hart);
}
