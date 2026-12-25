/*
 * SPDX-FileCopyrightText: 2026 ECOS Team <ecos-all@ict.ac.cn>
 *
 * SPDX-License-Identifier: MulanPSL-2.0
 */

#ifndef RVISS_RISCV64_FP_STATE_H
#define RVISS_RISCV64_FP_STATE_H

#include "csr/f/encoding.h"
#include "csr/priv-m/encoding.h"
#include <cpu/csr_state.h>

/* Architectural state shared by FP instructions and CSR accesses. */
static inline bool fp_enabled(const CsrState *csr) {
  return (csr->mstatus & MSTATUS_FS) != MSTATUS_FS_OFF;
}

static inline void fp_mark_dirty(CsrState *csr) {
  csr->mstatus = (csr->mstatus & ~MSTATUS_FS) | MSTATUS_FS_DIRTY;
}

static inline unsigned fp_frm(const CsrState *csr) {
  return (unsigned)((csr->fcsr & FCSR_FRM) >> FCSR_FRM_SHIFT);
}

#endif /* RVISS_RISCV64_FP_STATE_H */
