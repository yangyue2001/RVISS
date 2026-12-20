/*
 * SPDX-FileCopyrightText: 2026 ECOS Team <ecos-all@ict.ac.cn>
 *
 * SPDX-License-Identifier: MulanPSL-2.0
 */

#ifndef RVISS_RISCV64_PMP_H
#define RVISS_RISCV64_PMP_H

#include "mmu.h"
#include <common.h>

/* Empty or overflowing spans are invalid even without PMP. */
static inline bool pmp_span_valid(paddr_t addr, size_t len) {
  return len != 0 && paddr_bits(addr) <= UINT64_MAX - len;
}

#ifdef CONFIG_RV_PMP
bool riscv_pmp_check(const PmpState *pmp, paddr_t addr, size_t len,
                     MemAccessType type, Priv privilege);
#else
static inline bool riscv_pmp_check(const PmpState *pmp, paddr_t addr,
                                   size_t len, MemAccessType type,
                                   Priv privilege) {
  return pmp_span_valid(addr, len);
}
#endif

#endif
