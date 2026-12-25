/*
 * SPDX-FileCopyrightText: 2026 ECOS Team <ecos-all@ict.ac.cn>
 *
 * SPDX-License-Identifier: MulanPSL-2.0
 */

#include "f.h"

#include "fp_state.h"

bool csr_check_fp(const CpuArchState *arch, const CsrDesc *csr) {
  (void)csr;
  return fp_enabled(&arch->csr);
}

void csr_write_fp(CpuState *hart, const CsrDesc *csr, word_t value) {
  csr_default_write(&hart->arch.csr, csr, value);
  fp_mark_dirty(&hart->arch.csr);
}

/* Shift frm from fcsr[7:5] to [2:0] on reads. A mask alone cannot do this. */
word_t csr_read_frm(const CpuState *hart, const CsrDesc *csr) {
  (void)csr;
  return fp_frm(&hart->arch.csr);
}

void csr_write_frm(CpuState *hart, const CsrDesc *csr, word_t value) {
  (void)csr;
  hart->arch.csr.fcsr = (hart->arch.csr.fcsr & FCSR_FFLAGS) |
                        ((value << FCSR_FRM_SHIFT) & FCSR_FRM);
  fp_mark_dirty(&hart->arch.csr);
}
