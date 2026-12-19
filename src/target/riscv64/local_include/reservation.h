/*
 * SPDX-FileCopyrightText: 2026 ECOS Team <ecos-all@ict.ac.cn>
 *
 * SPDX-License-Identifier: MulanPSL-2.0
 */

#ifndef RVISS_RISCV64_RESERVATION_H
#define RVISS_RISCV64_RESERVATION_H

#include <cpu/cpu.h>

static inline void reservation_set(Reservation *res, paddr_t addr,
                                   uint8_t len) {
  *res = (Reservation){.addr = addr, .len = len, .valid = true};
}

static inline bool reservation_match(const Reservation *res, paddr_t addr,
                                     uint8_t len) {
  return res->valid && paddr_bits(res->addr) == paddr_bits(addr) &&
         res->len == len;
}

static inline void reservation_clear(Reservation *res) { res->valid = false; }

#endif /* RVISS_RISCV64_RESERVATION_H */
