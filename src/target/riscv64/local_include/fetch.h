/*
 * SPDX-FileCopyrightText: 2026 ECOS Team <ecos-all@ict.ac.cn>
 *
 * SPDX-License-Identifier: MulanPSL-2.0
 */

#ifndef RVISS_RISCV64_FETCH_H
#define RVISS_RISCV64_FETCH_H

#include "trap.h"
#include <cpu/cpu.h>

typedef struct {
  uint32_t raw;
  uint8_t length;
} FetchedInstr;

static inline bool riscv_is_compressed(uint32_t raw) { return (raw & 3) != 3; }

/* Publish a complete instruction only on success. */
TrapResult riscv_fetch(const CpuState *hart, vaddr_t pc, FetchedInstr *instr);

#endif
