/*
 * SPDX-FileCopyrightText: 2026 ECOS Team <ecos-all@ict.ac.cn>
 *
 * SPDX-License-Identifier: MulanPSL-2.0
 */

#ifndef RVISS_RISCV64_CSR_SSTC_H
#define RVISS_RISCV64_CSR_SSTC_H

#include "csr/internal.h"

bool csr_check_stimecmp(const CpuArchState *arch, const CsrDesc *csr);

#endif
