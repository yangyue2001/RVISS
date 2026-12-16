/*
 * SPDX-FileCopyrightText: 2026 ECOS Team <ecos-all@ict.ac.cn>
 *
 * SPDX-License-Identifier: MulanPSL-2.0
 */

#ifndef RVISS_RISCV64_CSR_ZICNTR_H
#define RVISS_RISCV64_CSR_ZICNTR_H

#include "csr.h"
#include "encoding.h"
#include <autoconf.h>

#ifdef CONFIG_RV_ZICNTR
bool csr_check_counter(CpuState* hart, const CsrDesc* csr, bool write);
word_t csr_read_time(CpuState* hart, const CsrDesc* csr);
#endif

#endif
