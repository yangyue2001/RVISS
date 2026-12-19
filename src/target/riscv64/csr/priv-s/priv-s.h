/*
 * SPDX-FileCopyrightText: 2026 ECOS Team <ecos-all@ict.ac.cn>
 *
 * SPDX-License-Identifier: MulanPSL-2.0
 */

#ifndef RVISS_RISCV64_CSR_PRIV_S_H
#define RVISS_RISCV64_CSR_PRIV_S_H

#include "../priv-m/priv-m.h"
#include "csr/internal.h"
#include <autoconf.h>

#define SSTATUS_WRITE_MASK MSTATUS_S_WRITE_MASK
#define SSTATUS_READ_MASK (SSTATUS_WRITE_MASK | MSTATUS_UXL | MSTATUS_SD)

#define SIE_WRITE_MASK MIDELEG_MASK
#define SIE_READ_MASK MIDELEG_MASK

#define SIP_WRITE_MASK (MIP_SSIP | LCOFI_MASK)
#define SIP_READ_MASK MIDELEG_MASK

#define SCOUNTEREN_MASK MCOUNTEREN_MASK

void csr_write_scause(CpuState *hart, const CsrDesc *csr, word_t value);
word_t csr_read_sie(CpuState *hart, const CsrDesc *csr);
void csr_write_sie(CpuState *hart, const CsrDesc *csr, word_t value);
word_t csr_read_sip(CpuState *hart, const CsrDesc *csr);
void csr_write_sip(CpuState *hart, const CsrDesc *csr, word_t value);
bool csr_check_satp(const CpuState *hart, const CsrDesc *csr);
#ifdef CONFIG_RV_SSTC
bool csr_check_stimecmp(const CpuState *hart, const CsrDesc *csr);
#endif
void csr_write_satp(CpuState *hart, const CsrDesc *csr, word_t value);

#endif
