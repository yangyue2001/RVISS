/*
 * SPDX-FileCopyrightText: 2026 ECOS Team <ecos-all@ict.ac.cn>
 *
 * SPDX-License-Identifier: MulanPSL-2.0
 */

#ifndef RVISS_CPU_CPU_H
#define RVISS_CPU_CPU_H

#include <autoconf.h>
#include <common.h>
#include <cpu/csr_state.h>
#include <cpu/inputs.h>
#ifdef CONFIG_RV_SOFT_TLB
#include <cpu/tlb_state.h>
#endif

/* Privilege encodings match mstatus.MPP: U=0, S=1, M=3. */
typedef enum { PRV_U = 0, PRV_S = 1, PRV_M = 3 } Priv;

typedef struct {
  paddr_t addr;
  uint8_t len;
  bool valid;
} Reservation;

typedef struct {
  reg_t gpr[32];
  freg_t fpr[32];
  vaddr_t pc;
  Priv priv;
  CsrState csr;
  Reservation reservation;
} CpuArchState;

typedef struct {
  uint64_t low;
  uint64_t high; /* Exclusive. */
  uint8_t cfg;
} PmpRange;

/* Active ranges in CSR priority order, derived from PmpState. */
typedef struct {
  PmpRange ranges[CPU_PMP_ENTRIES];
  unsigned range_count;
} PmpTable;

#ifdef CONFIG_RV_INSN_CACHE
typedef struct {
  vaddr_t pc;
  Priv priv;
  uint32_t generation; /* Zero denotes an empty slot. */
  /* Private fetch and decode result, copied by value in step.c. */
  unsigned char payload[32];
} RiscvInsnEntry;

typedef struct {
  uint32_t generation;
  RiscvInsnEntry entries[4096];
} RiscvInsnCache;
#endif

#if defined(CONFIG_RV_PMP) || defined(CONFIG_RV_ZIHPM) ||                      \
    defined(CONFIG_RV_SOFT_TLB)
#define RVISS_HAS_CPU_RUNTIME
typedef struct {
#ifdef CONFIG_RV_PMP
  PmpTable pmp;
#endif
#ifdef CONFIG_RV_ZIHPM
  uint32_t hpm_active[4]; /* Indexed by privilege encoding. */
#endif
#ifdef CONFIG_RV_SOFT_TLB
  RiscvTlbState tlb;
#endif
#ifdef CONFIG_RV_INSN_CACHE
  RiscvInsnCache insns;
#endif
} CpuRuntimeState;
#endif

typedef struct {
  CpuArchState arch;
#ifdef RVISS_HAS_CPU_RUNTIME
  CpuRuntimeState runtime;
#endif
  HartInputs inputs;
  /* After WFI retires, wait for an individually enabled interrupt. */
  bool wfi_sleep;
} CpuState;

/* Build capabilities, independent of hart state such as satp and counteren. */
enum { CPU_CACHE_BLOCK_BYTES = 64 };

typedef struct {
  unsigned max_paging_bits;      /* Highest supported VA width: 39 or 48. */
  const char *const *extensions; /* Static ISA names, base first (i). */
  size_t extension_count;
} CpuFeatures;

CpuFeatures cpu_features(void);
void cpu_reset(CpuState *hart, word_t hart_id, vaddr_t reset_pc);
/* Rebuild before resuming after direct changes to arch, executable memory,
 * page tables, memory mappings or their callbacks outside guest execution.
 * Does not modify arch, the platform inputs or the WFI wait flag. */
void cpu_rebuild_runtime(CpuState *hart);
const char *cpu_priv_name(Priv priv);

#endif /* RVISS_CPU_CPU_H */
