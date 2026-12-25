/*
 * SPDX-FileCopyrightText: 2026 ECOS Team <ecos-all@ict.ac.cn>
 *
 * SPDX-License-Identifier: MulanPSL-2.0
 */

#ifndef RVISS_RISCV64_CSR_F_H
#define RVISS_RISCV64_CSR_F_H

#include "csr/internal.h"
#include "encoding.h"

#define FFLAGS_READ_MASK FCSR_FFLAGS
#define FFLAGS_WRITE_MASK FCSR_FFLAGS
#define FCSR_READ_MASK (FCSR_FFLAGS | FCSR_FRM)
#define FCSR_WRITE_MASK FCSR_READ_MASK

bool csr_check_fp(const CpuArchState *arch, const CsrDesc *csr);
void csr_write_fp(CpuState *hart, const CsrDesc *csr, word_t value);
word_t csr_read_frm(const CpuState *hart, const CsrDesc *csr);
void csr_write_frm(CpuState *hart, const CsrDesc *csr, word_t value);

#endif
