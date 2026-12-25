/*
 * SPDX-FileCopyrightText: 2026 ECOS Team <ecos-all@ict.ac.cn>
 *
 * SPDX-License-Identifier: MulanPSL-2.0
 */

#ifndef RVISS_RISCV64_CSR_PMP_H
#define RVISS_RISCV64_CSR_PMP_H

#include "csr/internal.h"

word_t csr_read_pmp(const CpuState *hart, const CsrDesc *csr);
void csr_write_pmp(CpuState *hart, const CsrDesc *csr, word_t value);

#endif
