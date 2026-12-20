/*
 * SPDX-FileCopyrightText: 2026 ECOS Team <ecos-all@ict.ac.cn>
 *
 * SPDX-License-Identifier: MulanPSL-2.0
 */

#ifndef RVISS_CPU_CPU_H
#define RVISS_CPU_CPU_H

#include <common.h>
#include <cpu/csr_state.h>

/* Sample at each hart step. Keep external SEIP separate from software SEIP. */
typedef struct {
  uint64_t time;
  bool msip;
  bool mtip;
  bool meip;
  bool seip;
} HartInputs;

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

  HartInputs inputs;
  Reservation reservation;
  /* After WFI retires, wait for an individually enabled interrupt. */
  bool wfi_sleep;
} CpuState;

/* Build capabilities, independent of hart state such as satp and counteren. */
enum { CPU_CACHE_BLOCK_BYTES = 64 };

typedef struct {
  unsigned max_paging_bits; /* Highest supported VA width: 39 or 48. */
  bool zicntr;
  const char *const *extensions; /* Static multi-letter ISA names. */
  size_t extension_count;
} CpuFeatures;

/* Implemented in src/target/riscv64/cpu.c. */
CpuFeatures cpu_features(void);
void cpu_reset(CpuState *hart, vaddr_t reset_pc);
const char *cpu_priv_name(Priv priv);

#endif /* RVISS_CPU_CPU_H */
