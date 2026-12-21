/*
 * SPDX-FileCopyrightText: 2026 ECOS Team <ecos-all@ict.ac.cn>
 *
 * SPDX-License-Identifier: MulanPSL-2.0
 */

#ifndef RVISS_RISCV64_CSR_PRIV_H
#define RVISS_RISCV64_CSR_PRIV_H

#include "internal.h"

/* Shared WARL rules for the machine and supervisor register pairs. */
void csr_write_tvec(CpuState *hart, const CsrDesc *csr, word_t value);
void csr_write_cause(CpuState *hart, const CsrDesc *csr, word_t value,
                     word_t exc_mask, word_t intr_mask);
void csr_write_envcfg(CpuState *hart, const CsrDesc *csr, word_t value);

#endif
