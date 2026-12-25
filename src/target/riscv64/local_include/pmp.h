/*
 * SPDX-FileCopyrightText: 2026 ECOS Team <ecos-all@ict.ac.cn>
 *
 * SPDX-License-Identifier: MulanPSL-2.0
 */

#ifndef RVISS_RISCV64_PMP_H
#define RVISS_RISCV64_PMP_H

#include "csr/pmp/encoding.h" // IWYU pragma: export
#include <autoconf.h>
#include <cpu/cpu.h>

/* Empty or overflowing spans are invalid even without PMP. */
static inline bool pmp_span_valid(paddr_t addr, size_t len) {
  return len != 0 && paddr_bits(addr) <= UINT64_MAX - len;
}

#ifdef CONFIG_RV_PMP
/* OFF/TOR hide the grain bits. NAPOT keeps the highest of those bits
 * programmable and forces the lower ones to one. */
static inline word_t pmpaddr_view(word_t raw, uint8_t cfg) {
  const word_t mask = (CONFIG_RV_PMP_GRANULARITY >> PMPADDR_SHIFT) - 1;
  return (cfg & PMP_AMATCH) == PMP_AMATCH_NAPOT ? raw | (mask >> 1)
                                                : raw & ~mask;
}

void riscv_pmp_rebuild(const PmpState *pmp, PmpTable *table);

/* The first matching entry must grant every requested permission. */
bool riscv_pmp_check(const PmpTable *pmp, paddr_t addr, size_t len,
                     unsigned permissions, Priv privilege);
#else
static inline bool riscv_pmp_check(const PmpTable *pmp, paddr_t addr,
                                   size_t len, unsigned permissions,
                                   Priv privilege) {
  return pmp_span_valid(addr, len);
}
#endif

#endif
