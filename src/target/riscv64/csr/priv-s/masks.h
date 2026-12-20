/*
 * SPDX-FileCopyrightText: 2026 ECOS Team <ecos-all@ict.ac.cn>
 *
 * SPDX-License-Identifier: MulanPSL-2.0
 */

#ifndef RVISS_RISCV64_CSR_PRIV_S_MASKS_H
#define RVISS_RISCV64_CSR_PRIV_S_MASKS_H

#include "csr/priv-m/masks.h"

/* Supervisor views reuse the implemented machine fields. */
#define SSTATUS_WRITE_MASK MSTATUS_S_WRITE_MASK
#define SSTATUS_READ_MASK (SSTATUS_WRITE_MASK | MSTATUS_UXL | MSTATUS_SD)
#define SENVCFG_MASK ENVCFG_SHARED_MASK
#define SCOUNTEREN_MASK MCOUNTEREN_MASK

/* mideleg further restricts interrupt visibility at run time. */
#define SIE_READ_MASK MIDELEG_MASK
#define SIE_WRITE_MASK MIDELEG_MASK
#define SIP_READ_MASK MIDELEG_MASK
#define SIP_WRITE_MASK (MIP_SSIP | LCOFI_MASK)

#define SCAUSE_EXC_MASK MEDELEG_MASK
#define SCAUSE_INTR_MASK MIDELEG_MASK

#endif
