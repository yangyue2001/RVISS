/*
 * SPDX-FileCopyrightText: 2026 ECOS Team <ecos-all@ict.ac.cn>
 *
 * SPDX-License-Identifier: MulanPSL-2.0
 */

#ifndef RVISS_RISCV64_CSR_H
#define RVISS_RISCV64_CSR_H

#include <common.h>
#include <cpu/cpu.h>

typedef enum {
  kCsrRead,
  kCsrWrite,
  kCsrSwap,
  kCsrSet,
  kCsrClear,
} CsrOp;

/* old receives the architectural value before the write, even when set/clear
 * uses raw storage. Only kCsrWrite skips the read and permits old == NULL.
 * An illegal access returns false before any read or write side effects. */
bool csr_access(CpuState *hart, uint16_t addr, CsrOp op, word_t src,
                word_t *old);

/* Apply nonzero reset values after cpu_reset clears the hart. */
void csr_init(CpuState *hart, word_t hart_id);

#endif /* RVISS_RISCV64_CSR_H */
