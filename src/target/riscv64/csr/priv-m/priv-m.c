/*
 * SPDX-FileCopyrightText: 2026 ECOS Team <ecos-all@ict.ac.cn>
 *
 * SPDX-License-Identifier: MulanPSL-2.0
 */

#include "priv-m.h"

#include "csr/priv.h"
#include "encoding.h"
#include "masks.h"
#include <autoconf.h>
#include <cpu/interrupt.h>

/* Both mstatus and sstatus report SD from the current dirty fields. */
word_t csr_read_mstatus(CpuState *hart, const CsrDesc *csr) {
  word_t value = hart->csr.mstatus & ~MSTATUS_SD;
  if ((value & MSTATUS_FS) == MSTATUS_FS_DIRTY ||
      (value & MSTATUS_VS) == MSTATUS_VS_DIRTY ||
      (value & MSTATUS_XS) == MSTATUS_XS_DIRTY)
    value |= MSTATUS_SD;
  return value & csr->read_mask;
}

/* Invalid MPP retains its value. Neither view can write SD. */
void csr_write_mstatus(CpuState *hart, const CsrDesc *csr, word_t value) {
  word_t merged =
      (hart->csr.mstatus & ~csr->write_mask) | (value & csr->write_mask);

  if ((merged & MSTATUS_MPP) == MSTATUS_MPP_RESERVED) {
    merged = (merged & ~MSTATUS_MPP) | (hart->csr.mstatus & MSTATUS_MPP);
  }

  hart->csr.mstatus = merged;
}

void csr_write_mcause(CpuState *hart, const CsrDesc *csr, word_t value) {
  csr_write_cause(hart, csr, value, MCAUSE_EXC_MASK, MCAUSE_INTR_MASK);
}

word_t csr_read_mip(CpuState *hart, const CsrDesc *csr) {
  return cpu_read_mip(hart) & csr->read_mask;
}

void csr_write_mip(CpuState *hart, const CsrDesc *csr, word_t value) {
#ifdef CONFIG_RV_SSTC
  if (hart->csr.menvcfg & MENVCFG_STCE)
    value = (value & ~MIP_STIP) | (hart->csr.mip & MIP_STIP);
#endif
  csr_default_write(hart, csr, value);
}

word_t csr_read_misa(CpuState *hart, const CsrDesc *csr) {
  (void)hart;
  (void)csr;
  return MISA_VALUE;
}
