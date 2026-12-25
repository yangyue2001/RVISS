/*
 * SPDX-FileCopyrightText: 2026 ECOS Team <ecos-all@ict.ac.cn>
 *
 * SPDX-License-Identifier: MulanPSL-2.0
 */

#ifndef RVISS_RISCV64_MMU_H
#define RVISS_RISCV64_MMU_H

#include "access_types.h" // IWYU pragma: export
#include "csr/priv-s/encoding.h"
#include "mmu/encoding.h"
#include <autoconf.h>
#include <cpu/cpu.h>

#ifdef CONFIG_RV_SVPBMT
typedef enum {
  kPbmtPma = 0, /* No override, including Bare. */
  kPbmtNc = 1,
  kPbmtIo = 2,
} Pbmt;
#endif

/* The caller supplies the issuing hart's translation state and effective
 * privilege, including MPRV for data accesses. The walker uses PMP only
 * for implicit PTE reads. */
typedef struct {
  vaddr_t vaddr;
  MemAccessType type;
  Priv privilege;
  reg_t satp;
  bool mxr;
  bool sum;
#ifdef CONFIG_RV_SVPBMT
  bool pbmte;
#endif
  const PmpTable *pmp;
} MmuRequest;

/* Success carries a physical address and its attributes. On failure only
 * cause and tval are valid. */
typedef struct {
  bool exception;
  union {
#ifdef CONFIG_RV_SVPBMT
    Pbmt pbmt;
#endif
    Exception cause;
  };
  union {
    paddr_t paddr;
    word_t tval;
  };
} MmuResult;

static inline bool mmu_default_memory_type(const MmuResult *result) {
#ifdef CONFIG_RV_SVPBMT
  return result->pbmt == kPbmtPma;
#else
  (void)result;
  return true;
#endif
}

static inline MmuResult mmu_result_paddr(paddr_t paddr) {
  return (MmuResult){.paddr = paddr};
}
static inline MmuResult mmu_result_fault(Exception cause, vaddr_t vaddr) {
  return (MmuResult){
      .exception = true, .cause = cause, .tval = vaddr_bits(vaddr)};
}

/* Includes PMP/PMA checks for PTE reads. The returned target address still
 * requires its own PMP/PMA checks with the full access length. */
MmuResult riscv_mmu_translate(const MmuRequest *request);

/* CSR writes and page walks share this check. Bare returns 0; unsupported modes
 * return -1. */
static inline int satp_paging_levels(reg_t satp) {
  switch (satp & SATP64_MODE) {
  case SATP64_MODE_BARE:
    return 0;
  case SATP64_MODE_SV39:
    return RISCV_SV39_LEVELS;
#ifdef CONFIG_RV_SV48
  case SATP64_MODE_SV48:
    return RISCV_SV48_LEVELS;
#endif
  default:
    return -1;
  }
}

static inline int mmu_paging_levels(const MmuRequest *req) {
  return req->privilege == PRV_M ? 0 : satp_paging_levels(req->satp);
}

#endif
