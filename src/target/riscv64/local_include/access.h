/*
 * SPDX-FileCopyrightText: 2026 ECOS Team <ecos-all@ict.ac.cn>
 *
 * SPDX-License-Identifier: MulanPSL-2.0
 */

#ifndef RVISS_RISCV64_ACCESS_H
#define RVISS_RISCV64_ACCESS_H

#include "trap.h"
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

MemResult riscv_load(CpuState *hart, vaddr_t addr, size_t len);
MemResult riscv_store(CpuState *hart, vaddr_t addr, size_t len, word_t data);

/* Data operations that need a prepared target rather than a scalar transfer. */
typedef enum {
  kRamRead,     /* LR */
  kRamWrite,    /* SC and CBO.ZERO */
  kAmo,         /* A write requiring read permission and AMO support. */
  kCacheManage, /* A read permission check that also allows MMIO. */
} DataAccess;

/* Resolve a naturally aligned data span without transferring target data.
 * Page walks may read PTEs. Only success publishes an instruction-local target.
 */
TrapResult riscv_access_prepare(CpuState *hart, vaddr_t addr, size_t len,
                                DataAccess access, MemTarget *target);

#endif /* RVISS_RISCV64_ACCESS_H */
