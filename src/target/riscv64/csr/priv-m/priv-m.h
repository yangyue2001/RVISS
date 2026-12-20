/*
 * SPDX-FileCopyrightText: 2026 ECOS Team <ecos-all@ict.ac.cn>
 *
 * SPDX-License-Identifier: MulanPSL-2.0
 */

#ifndef RVISS_RISCV64_CSR_PRIV_M_H
#define RVISS_RISCV64_CSR_PRIV_M_H

#include "csr/internal.h"

word_t csr_read_mstatus(CpuState *hart, const CsrDesc *csr);
void csr_write_mstatus(CpuState *hart, const CsrDesc *csr, word_t value);
void csr_init_mstatus(CpuState *hart, const CsrDesc *csr);
void csr_write_mcause(CpuState *hart, const CsrDesc *csr, word_t value);
word_t csr_read_mip(CpuState *hart, const CsrDesc *csr);
void csr_write_mip(CpuState *hart, const CsrDesc *csr, word_t value);
void csr_write_envcfg(CpuState *hart, const CsrDesc *csr, word_t value);
word_t csr_read_misa(CpuState *hart, const CsrDesc *csr);

#endif
