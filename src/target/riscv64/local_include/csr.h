/*
 * SPDX-FileCopyrightText: 2026 ECOS Team <ecos-all@ict.ac.cn>
 *
 * SPDX-License-Identifier: MulanPSL-2.0
 */

#ifndef RVISS_RISCV64_CSR_H
#define RVISS_RISCV64_CSR_H

#include <autoconf.h>
#include <common.h>
#include <cpu/cpu.h>

typedef enum {
  kCsrRead,
  kCsrWrite,
  kCsrSwap,
  kCsrSet,
  kCsrClear,
} CsrOp;

/* Only kCsrWrite skips the read and permits a NULL old value.
 * An illegal access returns false before any read or write side effects. */
bool csr_access(CpuState *hart, uint16_t addr, CsrOp op, word_t src,
                word_t *old);

/* Initialize implemented CSRs that have an init callback. */
void csr_init(CpuState *hart);

#ifdef CONFIG_RV_ZIHPM
void csr_count_hpm(CpuState *hart, uint32_t active);
#endif

#endif /* RVISS_RISCV64_CSR_H */
