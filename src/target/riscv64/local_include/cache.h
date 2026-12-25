/*
 * SPDX-FileCopyrightText: 2026 ECOS Team <ecos-all@ict.ac.cn>
 *
 * SPDX-License-Identifier: MulanPSL-2.0
 */

#ifndef RVISS_RISCV64_CACHE_H
#define RVISS_RISCV64_CACHE_H

#include <cpu/cpu.h>

/* FENCE.I synchronizes the local instruction stream, not page tables. */
#ifdef CONFIG_RV_INSN_CACHE
void riscv_flush_instructions(CpuState *hart);
#else
static inline void riscv_flush_instructions(CpuState *hart) { (void)hart; }
#endif

/* A virtual-PC hit also reuses the original translation and execute check. */
#ifdef CONFIG_RV_SOFT_TLB
void riscv_flush_translations(CpuState *hart);
#else
static inline void riscv_flush_translations(CpuState *hart) { (void)hart; }
#endif

#endif /* RVISS_RISCV64_CACHE_H */
