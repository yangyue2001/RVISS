/*
 * SPDX-FileCopyrightText: 2026 ECOS Team <ecos-all@ict.ac.cn>
 *
 * SPDX-License-Identifier: MulanPSL-2.0
 */

#ifndef RVISS_RISCV64_ZIHPM_H
#define RVISS_RISCV64_ZIHPM_H

#include "csr/internal.h"
#include <autoconf.h>

#define HPM_INSTRET (1ull << 0)
#ifdef CONFIG_RV_SSCOFPMF
#define HPM_OF (1ull << 63)
#define HPM_MINH (1ull << 62)
#define HPM_SINH (1ull << 61)
#define HPM_UINH (1ull << 60)
#define HPM_EVENT_MASK (HPM_OF | HPM_MINH | HPM_SINH | HPM_UINH | HPM_INSTRET)
word_t csr_read_scountovf(CpuState *hart, const CsrDesc *csr);
#else
#define HPM_EVENT_MASK HPM_INSTRET
#endif

void csr_write_hpmevent(CpuState *hart, const CsrDesc *csr, word_t value);

#endif
