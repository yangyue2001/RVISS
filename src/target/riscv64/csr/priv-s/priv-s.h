/*
 * SPDX-FileCopyrightText: 2026 ECOS Team <ecos-all@ict.ac.cn>
 *
 * SPDX-License-Identifier: MulanPSL-2.0
 */

#ifndef RVISS_RISCV64_CSR_PRIV_S_H
#define RVISS_RISCV64_CSR_PRIV_S_H

#include "csr/internal.h"

word_t csr_read_sie(const CpuState *hart, const CsrDesc *csr);
word_t csr_read_sip(const CpuState *hart, const CsrDesc *csr);
void csr_write_delegated(CpuState *hart, const CsrDesc *csr, word_t value);
bool csr_check_satp(const CpuArchState *arch, const CsrDesc *csr);
void csr_write_satp(CpuState *hart, const CsrDesc *csr, word_t value);

#endif
