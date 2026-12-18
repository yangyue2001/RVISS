/*
 * SPDX-FileCopyrightText: 2026 ECOS Team <ecos-all@ict.ac.cn>
 *
 * SPDX-License-Identifier: MulanPSL-2.0
 */

#include "priv-u.h"

#include "fp_state.h"

bool csr_check_fp(const CpuState *hart, const CsrDesc *csr) {
  (void)csr;
  return fp_enabled(hart);
}

void csr_write_fp(CpuState *hart, const CsrDesc *csr, word_t value) {
  csr_default_write(hart, csr, value);
  fp_mark_dirty(hart);
}

/* Shift frm from fcsr[7:5] to [2:0] on reads. A mask alone cannot do this. */
word_t csr_read_frm(CpuState *hart, const CsrDesc *csr) {
  (void)csr;
  return fp_frm(hart);
}

void csr_write_frm(CpuState *hart, const CsrDesc *csr, word_t value) {
  (void)csr;
  hart->csr.fcsr = (hart->csr.fcsr & FFLAGS_WRITE_MASK) |
                   ((value & FRM_WRITE_MASK) << FCSR_FRM_SHIFT);
  fp_mark_dirty(hart);
}
