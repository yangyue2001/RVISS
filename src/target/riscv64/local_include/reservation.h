/*
 * SPDX-FileCopyrightText: 2026 ECOS Team <ecos-all@ict.ac.cn>
 *
 * SPDX-License-Identifier: MulanPSL-2.0
 */

#ifndef RVISS_RISCV64_RESERVATION_H
#define RVISS_RISCV64_RESERVATION_H

#include <cpu/cpu.h>

static inline void reservation_set(CpuState *hart, vaddr_t addr, int len) {
  hart->reservation_valid = true;
  hart->reservation_addr = addr;
  hart->reservation_len = (uint8_t)len;
}

static inline bool reservation_match(const CpuState *hart, vaddr_t addr,
                                     int len) {
  /* A different VA alias is allowed to fail its SC in the current model. */
  return hart->reservation_valid && vaddr_equal(hart->reservation_addr, addr) &&
         hart->reservation_len == (uint8_t)len;
}

static inline void reservation_clear(CpuState *hart) {
  hart->reservation_valid = false;
}

#endif /* RVISS_RISCV64_RESERVATION_H */
