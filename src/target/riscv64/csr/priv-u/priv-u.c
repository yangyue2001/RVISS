/*
 * SPDX-FileCopyrightText: 2026 ECOS Team <ecos-all@ict.ac.cn>
 *
 * SPDX-License-Identifier: MulanPSL-2.0
 */

#include "priv-u.h"

#include "csr/priv-m/encoding.h"

bool csr_check_fp(CpuState *hart, const CsrDesc *csr, bool write) {
  (void)csr;
  (void)write;
  return (hart->csr.mstatus & MSTATUS_FS) != 0;
}

static void csr_fp_dirty(CpuState *hart) {
  hart->csr.mstatus = (hart->csr.mstatus & ~MSTATUS_FS) | MSTATUS_FS_DIRTY;
}

void csr_write_fp(CpuState *hart, const CsrDesc *csr, word_t value) {
  csr_default_write(hart, csr, value);
  csr_fp_dirty(hart);
}

/* Shift frm from fcsr[7:5] to [2:0] on reads. A mask alone cannot do this. */
word_t csr_read_frm(CpuState *hart, const CsrDesc *csr) {
  (void)csr;
  return (hart->csr.fcsr >> FCSR_FRM_SHIFT) & FRM_READ_MASK;
}

void csr_write_frm(CpuState *hart, const CsrDesc *csr, word_t value) {
  (void)csr;
  hart->csr.fcsr = (hart->csr.fcsr & FFLAGS_WRITE_MASK) |
                   ((value & FRM_WRITE_MASK) << FCSR_FRM_SHIFT);
  csr_fp_dirty(hart);
}
