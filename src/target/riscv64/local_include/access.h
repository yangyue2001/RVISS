/*
 * SPDX-FileCopyrightText: 2026 ECOS Team <ecos-all@ict.ac.cn>
 *
 * SPDX-License-Identifier: MulanPSL-2.0
 */

#ifndef RVISS_RISCV64_ACCESS_H
#define RVISS_RISCV64_ACCESS_H

#include "mmu.h"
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

MemResult riscv_vaddr_access(const CpuState *hart, vaddr_t addr, size_t len,
                             MemAccessType type, word_t write_data);

typedef enum {
  kRamOnly,
  kAllowMmio,
  kMisalignedScalar, /* A whole misaligned load/store or either fragment. */
  kAmo, /* A write that also requires read permission and AMO support. */
} AccessPolicy;

/* Resolve one span without transferring target data. Page walks may read PTEs.
 * Only kMisalignedScalar allows arbitrary byte lengths and alignment; the
 * caller splits paged accesses first. Only success publishes a target, valid
 * for the current instruction. */
MemResult riscv_access_prepare(const CpuState *hart, vaddr_t addr, size_t len,
                               MemAccessType type, AccessPolicy policy,
                               MemTarget *target);

static inline MemResult riscv_ifetch(const CpuState *hart, vaddr_t addr,
                                     size_t len) {
  return riscv_vaddr_access(hart, addr, len, kMemIFetch, 0);
}
static inline MemResult riscv_load(const CpuState *hart, vaddr_t addr,
                                   size_t len) {
  return riscv_vaddr_access(hart, addr, len, kMemRead, 0);
}
static inline MemResult riscv_store(const CpuState *hart, vaddr_t addr,
                                    size_t len, word_t data) {
  return riscv_vaddr_access(hart, addr, len, kMemWrite, data);
}

#endif /* RVISS_RISCV64_ACCESS_H */
