/*
 * SPDX-FileCopyrightText: 2026 ECOS Team <ecos-all@ict.ac.cn>
 *
 * SPDX-License-Identifier: MulanPSL-2.0
 */

#include "priv-m.h"

#include <autoconf.h>
#include <cpu/csr_list.h>
#include <cpu/interrupt.h>

#include "pmp.h"

/* M-mode ECALL cannot be delegated. Interrupt numbers match mip bit indices. */
#define MCAUSE_EXC_MASK (MEDELEG_READ_MASK | (1ull << EXCP_M_ECALL))
#define MCAUSE_INTR_MASK MIE_READ_MASK

#define MISA_INIT                                                              \
  MISA_MXL_64 | MISA_I | MISA_M | MISA_A | MISA_F | MISA_D | MISA_C | MISA_S | \
      MISA_U

/* SD is derived, not stored. It is set if FS, VS or XS is Dirty. */
static void mstatus_update_sd(word_t *status) {
  const bool dirty = (*status & MSTATUS_FS) == MSTATUS_FS_DIRTY ||
                     (*status & MSTATUS_VS) == MSTATUS_VS_DIRTY ||
                     (*status & MSTATUS_XS) == MSTATUS_XS_DIRTY;
  if (dirty)
    *status |= MSTATUS_SD;
  else
    *status &= ~MSTATUS_SD;
}

word_t csr_read_mstatus(CpuState *hart, const CsrDesc *csr) {
  word_t value = hart->csr.mstatus;
  mstatus_update_sd(&value);
  return value & csr->read_mask;
}

/* Invalid MPP retains its value. sstatus uses a narrower mask. SD is read-only.
 */
void csr_write_mstatus(CpuState *hart, const CsrDesc *csr, word_t value) {
  word_t merged =
      (hart->csr.mstatus & ~csr->write_mask) | (value & csr->write_mask);

  if ((merged & MSTATUS_MPP) == (2ull << 11)) {
    merged = (merged & ~MSTATUS_MPP) | (hart->csr.mstatus & MSTATUS_MPP);
  }

  hart->csr.mstatus = merged;
}

void csr_init_mstatus(CpuState *hart, const CsrDesc *csr) {
  (void)csr;
  /* MPP=U and FS/VS/XS=Off imply SD=0. UXL and SXL are fixed at 64. */
  hart->csr.mstatus = MSTATUS_UXL_64 | MSTATUS_SXL_64;
}

void csr_write_mcause(CpuState *hart, const CsrDesc *csr, word_t value) {
  csr_write_cause(hart, csr, value, MCAUSE_EXC_MASK, MCAUSE_INTR_MASK);
}

word_t csr_read_mip(CpuState *hart, const CsrDesc *csr) {
  (void)csr;
  return cpu_read_mip(hart) & MIP_READ_MASK;
}

enum { BITS_PER_BYTE = 8, PMP_CFG_BYTES = 8 };

/* RV64 pmpcfg CSRs are two addresses apart and pack eight entries each. */
static unsigned pmp_cfg_index(word_t addr) {
  return (unsigned)(addr - CSR_PMPCFG0) * (PMP_CFG_BYTES / 2);
}

word_t csr_read_pmp(CpuState *hart, const CsrDesc *csr) {
#ifndef CONFIG_RV_PMP
  return 0;
#endif
  const word_t addr = csr->addr;
  if (addr >= CSR_PMPADDR0) {
    unsigned index = (unsigned)(addr - CSR_PMPADDR0);
    return index < CPU_PMP_ENTRIES ? hart->csr.pmp.pmpaddr[index] : 0;
  }
  if ((addr & 1) != 0 || addr < CSR_PMPCFG0)
    return 0;
  unsigned first = pmp_cfg_index(addr);
  word_t value = 0;
  for (unsigned i = 0; i < PMP_CFG_BYTES && first + i < CPU_PMP_ENTRIES; i++) {
    value |= (word_t)hart->csr.pmp.pmpcfg[first + i] << (BITS_PER_BYTE * i);
  }
  return value;
}

void csr_write_pmp(CpuState *hart, const CsrDesc *csr, word_t value) {
#ifndef CONFIG_RV_PMP
  return;
#endif
  const word_t addr = csr->addr;
  if (addr >= CSR_PMPADDR0) {
    unsigned index = (unsigned)(addr - CSR_PMPADDR0);
    if (index >= CPU_PMP_ENTRIES ||
        (hart->csr.pmp.pmpcfg[index] & PMP_LOCK) != 0) {
      return;
    }
    unsigned tor = (unsigned)PMP_AMATCH_TOR << PMP_AMATCH_SHIFT;
    if (index + 1 < CPU_PMP_ENTRIES &&
        (hart->csr.pmp.pmpcfg[index + 1] & (PMP_LOCK | PMP_AMATCH)) ==
            (PMP_LOCK | tor)) {
      return;
    }
    hart->csr.pmp.pmpaddr[index] = value & PMPADDR_ADDR_RV64;
    return;
  }
  if ((addr & 1) != 0 || addr < CSR_PMPCFG0)
    return;
  unsigned first = pmp_cfg_index(addr);
  word_t keep = PMP_READ | PMP_WRITE | PMP_EXEC | PMP_AMATCH | PMP_LOCK;
  for (unsigned i = 0; i < PMP_CFG_BYTES && first + i < CPU_PMP_ENTRIES; i++) {
    if ((hart->csr.pmp.pmpcfg[first + i] & PMP_LOCK) != 0)
      continue;
    uint8_t cfg = (uint8_t)((value >> (BITS_PER_BYTE * i)) & keep);
    if ((cfg & PMP_READ) == 0)
      cfg = (uint8_t)(cfg & ~PMP_WRITE);
    hart->csr.pmp.pmpcfg[first + i] = cfg;
  }
}

word_t csr_read_misa(CpuState *hart, const CsrDesc *csr) {
  (void)hart;
  (void)csr;
  word_t value = MISA_INIT;
#ifdef CONFIG_RV_HAS_B
  value |= MISA_B;
#endif
  return value;
}
