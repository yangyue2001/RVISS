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
#include "csr/sscofpmf/sscofpmf.h"
#define HPM_EVENT_MASK (HPM_INSTRET | SSCOFPMF_EVENT_MASK)
#else
#define HPM_EVENT_MASK HPM_INSTRET
#endif

void csr_write_hpmevent(CpuState *hart, const CsrDesc *csr, word_t value);

#endif
