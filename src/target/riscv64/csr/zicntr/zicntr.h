/*
 * SPDX-FileCopyrightText: 2026 ECOS Team <ecos-all@ict.ac.cn>
 *
 * SPDX-License-Identifier: MulanPSL-2.0
 */

#ifndef RVISS_RISCV64_CSR_ZICNTR_H
#define RVISS_RISCV64_CSR_ZICNTR_H

#include "csr/internal.h"

bool csr_check_counter(const CpuArchState *arch, const CsrDesc *csr);
word_t csr_read_time(const CpuState *hart, const CsrDesc *csr);

#endif
