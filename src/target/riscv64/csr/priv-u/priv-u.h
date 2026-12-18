/*
 * SPDX-FileCopyrightText: 2026 ECOS Team <ecos-all@ict.ac.cn>
 *
 * SPDX-License-Identifier: MulanPSL-2.0
 */

#ifndef RVISS_RISCV64_CSR_PRIV_U_H
#define RVISS_RISCV64_CSR_PRIV_U_H

#include "csr/internal.h"
#include "encoding.h"

#define FFLAGS_READ_MASK FCSR_FFLAGS
#define FFLAGS_WRITE_MASK FCSR_FFLAGS
#define FRM_READ_MASK (FCSR_FRM >> FCSR_FRM_SHIFT)
#define FRM_WRITE_MASK FRM_READ_MASK
#define FCSR_READ_MASK (FCSR_FFLAGS | FCSR_FRM)
#define FCSR_WRITE_MASK FCSR_READ_MASK

bool csr_check_fp(const CpuState *hart, const CsrDesc *csr);
void csr_write_fp(CpuState *hart, const CsrDesc *csr, word_t value);
word_t csr_read_frm(CpuState *hart, const CsrDesc *csr);
void csr_write_frm(CpuState *hart, const CsrDesc *csr, word_t value);

#endif
