/*
 * SPDX-FileCopyrightText: 2026 ECOS Team <ecos-all@ict.ac.cn>
 *
 * SPDX-License-Identifier: MulanPSL-2.0
 */

#ifndef RVISS_RISCV64_FP_STATE_H
#define RVISS_RISCV64_FP_STATE_H

#include "csr/priv-m/encoding.h"
#include "csr/priv-u/encoding.h"
#include <cpu/cpu.h>

/* Architectural state shared by FP instructions and CSR accesses. */
static inline bool fp_enabled(const CpuState *hart) {
  return (hart->csr.mstatus & MSTATUS_FS) != MSTATUS_FS_OFF;
}

static inline void fp_mark_dirty(CpuState *hart) {
  hart->csr.mstatus = (hart->csr.mstatus & ~MSTATUS_FS) | MSTATUS_FS_DIRTY;
}

static inline unsigned fp_frm(const CpuState *hart) {
  return (unsigned)((hart->csr.fcsr & FCSR_FRM) >> FCSR_FRM_SHIFT);
}

#endif /* RVISS_RISCV64_FP_STATE_H */
