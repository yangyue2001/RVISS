/*
 * SPDX-FileCopyrightText: 2026 ECOS Team <ecos-all@ict.ac.cn>
 *
 * SPDX-License-Identifier: MulanPSL-2.0
 */

#ifndef RVISS_RISCV64_ACCESS_H
#define RVISS_RISCV64_ACCESS_H

#include "access_types.h" // IWYU pragma: export
#include <common.h>
#include <cpu/cpu.h>
#include <memory/paddr.h>

typedef struct {
  bool exception;
  Exception cause;
  union {
    word_t data; /* Successful read. */
    word_t tval; /* Faulting address on exception. */
  };
} MemResult;

/* Start at {.addr = pc} for each instruction. Only the access layer advances
 * the cursor and decides whether the next halfword needs translation. */
typedef struct {
  vaddr_t addr;
  paddr_t next_pa;
  bool translated;
} FetchCursor;

MemResult riscv_ifetch16(const CpuState *hart, FetchCursor *cursor);

MemResult riscv_load(const CpuState *hart, vaddr_t addr, size_t len);
MemResult riscv_store(const CpuState *hart, vaddr_t addr, size_t len,
                      word_t data);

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
TrapResult riscv_access_prepare(const CpuState *hart, vaddr_t addr, size_t len,
                                MemAccessType type, AccessPolicy policy,
                                MemTarget *target);

#endif /* RVISS_RISCV64_ACCESS_H */
