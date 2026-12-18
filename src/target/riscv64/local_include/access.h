/*
 * SPDX-FileCopyrightText: 2026 ECOS Team <ecos-all@ict.ac.cn>
 *
 * SPDX-License-Identifier: MulanPSL-2.0
 */

#ifndef RVISS_RISCV64_ACCESS_H
#define RVISS_RISCV64_ACCESS_H

#include "mmu.h"
#include "reservation.h"
#include <common.h>
#include <cpu/cpu.h>
#include <memory/paddr.h>

typedef struct {
  bool exception;
  word_t tval;
  Exception cause;
  word_t data;
} MemResult;

static inline MemResult mem_result_ok(void) { return (MemResult){0}; }
static inline MemResult mem_result_data(word_t data) {
  return (MemResult){.data = data};
}
static inline MemResult mem_result_fault(Exception cause, word_t tval) {
  return (MemResult){.exception = true, .tval = tval, .cause = cause};
}

MemResult riscv_vaddr_access(CpuState *hart, vaddr_t addr, size_t len,
                             MemAccessType type, word_t write_data);
/* LR and SC request read and write respectively. AMO and CAS need both. */
MemResult riscv_atomic_prepare(CpuState *hart, vaddr_t addr, size_t len,
                               MemAccessType type, MemTarget *target);
MemResult riscv_amo_prepare(CpuState *hart, vaddr_t addr, size_t len,
                            MemTarget *target);

/* RVISS invalidates on each completed explicit store, including the first
 * span of a split store. A fault before any write preserves the reservation. */
static inline bool riscv_store_target(CpuState *hart, const MemTarget *target,
                                      const uint8_t *bytes) {
  if (!mem_target_write(target, bytes))
    return false;
  reservation_clear(hart);
  return true;
}

static inline MemResult riscv_ifetch(CpuState *hart, vaddr_t addr, size_t len) {
  return riscv_vaddr_access(hart, addr, len, kMemIFetch, 0);
}
static inline MemResult riscv_load(CpuState *hart, vaddr_t addr, size_t len) {
  return riscv_vaddr_access(hart, addr, len, kMemRead, 0);
}
static inline MemResult riscv_store(CpuState *hart, vaddr_t addr, size_t len,
                                    word_t data) {
  return riscv_vaddr_access(hart, addr, len, kMemWrite, data);
}

#endif /* RVISS_RISCV64_ACCESS_H */
