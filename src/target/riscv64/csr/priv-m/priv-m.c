/*
 * SPDX-FileCopyrightText: 2026 ECOS Team <ecos-all@ict.ac.cn>
 *
 * SPDX-License-Identifier: MulanPSL-2.0
 */

#include "priv-m.h"

#include "encoding.h"
#include "masks.h"
#include <autoconf.h>
#include <cpu/interrupt.h>

/* Both mstatus and sstatus report SD from the current dirty fields. */
word_t csr_read_mstatus(const CpuState *hart, const CsrDesc *csr) {
  word_t value = hart->arch.csr.mstatus & ~MSTATUS_SD;
  if ((value & MSTATUS_FS) == MSTATUS_FS_DIRTY ||
      (value & MSTATUS_VS) == MSTATUS_VS_DIRTY ||
      (value & MSTATUS_XS) == MSTATUS_XS_DIRTY)
    value |= MSTATUS_SD;
  return value & csr->read_mask;
}

/* Invalid MPP retains its value. Neither view can write SD. */
void csr_write_mstatus(CpuState *hart, const CsrDesc *csr, word_t value) {
  word_t merged =
      (hart->arch.csr.mstatus & ~csr->write_mask) | (value & csr->write_mask);

  if ((merged & MSTATUS_MPP) == MSTATUS_MPP_RESERVED) {
    merged = (merged & ~MSTATUS_MPP) | (hart->arch.csr.mstatus & MSTATUS_MPP);
  }

  hart->arch.csr.mstatus = merged;
}

/* Unsupported mcause codes preserve both the interrupt bit and the code. */
void csr_write_mcause(CpuState *hart, const CsrDesc *csr, word_t value) {
  const bool interrupt = (value & MCAUSE_INTERRUPT) != 0;
  const word_t code = value & MCAUSE_CODE;
  const word_t mask = interrupt ? MCAUSE_INTR_MASK : MCAUSE_EXC_MASK;
  if (code >= 64 || ((mask >> code) & 1) == 0)
    return;
  *csr_storage(&hart->arch.csr, csr) = value;
}

word_t csr_read_mip(const CpuState *hart, const CsrDesc *csr) {
  return cpu_read_mip(hart) & csr->read_mask;
}

void csr_write_mip(CpuState *hart, const CsrDesc *csr, word_t value) {
#ifdef CONFIG_RV_SSTC
  if (hart->arch.csr.menvcfg & MENVCFG_STCE)
    value = (value & ~MIP_STIP) | (hart->arch.csr.mip & MIP_STIP);
#endif
  csr_default_write(&hart->arch.csr, csr, value);
}

word_t csr_read_misa(const CpuState *hart, const CsrDesc *csr) {
  (void)hart;
  (void)csr;
  return MISA_VALUE;
}
