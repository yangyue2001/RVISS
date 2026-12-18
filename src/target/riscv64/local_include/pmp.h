/*
 * SPDX-FileCopyrightText: 2026 ECOS Team <ecos-all@ict.ac.cn>
 *
 * SPDX-License-Identifier: MulanPSL-2.0
 */

#ifndef RVISS_RISCV64_PMP_H
#define RVISS_RISCV64_PMP_H

#include "mmu.h"
#include <common.h>

enum {
  PMP_READ = 1 << 0,
  PMP_WRITE = 1 << 1,
  PMP_EXEC = 1 << 2,
  PMP_AMATCH_SHIFT = 3,
  PMP_AMATCH = (3 << PMP_AMATCH_SHIFT),
  PMP_LOCK = 1 << 7
};

enum {
  PMP_AMATCH_OFF,  /* Null (off)                            */
  PMP_AMATCH_TOR,  /* Top of Range                          */
  PMP_AMATCH_NA4,  /* Naturally aligned four-byte region    */
  PMP_AMATCH_NAPOT /* Naturally aligned power-of-two region */
};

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
