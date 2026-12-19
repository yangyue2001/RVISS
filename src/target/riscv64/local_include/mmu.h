/*
 * SPDX-FileCopyrightText: 2026 ECOS Team <ecos-all@ict.ac.cn>
 *
 * SPDX-License-Identifier: MulanPSL-2.0
 */

#ifndef RVISS_RISCV64_MMU_H
#define RVISS_RISCV64_MMU_H

#include "csr/priv-s/encoding.h"
#include <autoconf.h>
#include <cpu/cpu.h>
#include <trap.h>

#if defined(CONFIG_RV_SV39) || defined(CONFIG_RV_SV48)
#include "mmu/encoding.h"
#endif

typedef enum { kMemIFetch, kMemRead, kMemWrite } MemAccessType;

/* The caller supplies effective privilege, including MPRV for data accesses.
 * PMP state is used only for the page-table walk. */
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
  const PmpState *pmp;
} MmuRequest;

#ifdef CONFIG_RV_SVPBMT
typedef enum {
  kPbmtPma = 0, /* No override, including Bare. */
  kPbmtNc = 1,
  kPbmtIo = 2,
  kPbmtReserved = 3,
} Pbmt;
#endif

typedef struct {
  bool exception;
  word_t tval;
  Exception cause;
#ifdef CONFIG_RV_SVPBMT
  Pbmt pbmt;
#endif
  paddr_t paddr;
} MmuResult;

static inline MmuResult mmu_result_paddr(paddr_t paddr) {
  return (MmuResult){.paddr = paddr};
}
static inline MmuResult mmu_result_fault(Exception cause, vaddr_t vaddr) {
  return (MmuResult){
      .exception = true, .tval = vaddr_bits(vaddr), .cause = cause};
}

static inline Exception mem_misaligned_fault(MemAccessType type) {
  if (type == kMemIFetch)
    return EXCP_INST_ADDR_MIS;
  return type == kMemWrite ? EXCP_STORE_AMO_ADDR_MIS : EXCP_LOAD_ADDR_MIS;
}
static inline Exception mem_access_fault(MemAccessType type) {
  if (type == kMemIFetch)
    return EXCP_INST_ACCESS_FAULT;
  return type == kMemWrite ? EXCP_STORE_AMO_ACCESS_FAULT
                           : EXCP_LOAD_ACCESS_FAULT;
}
static inline Exception mem_page_fault(MemAccessType type) {
  if (type == kMemIFetch)
    return EXCP_INST_PAGE_FAULT;
  return type == kMemWrite ? EXCP_STORE_AMO_PAGE_FAULT : EXCP_LOAD_PAGE_FAULT;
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
#ifdef CONFIG_RV_SV39
  case SATP64_MODE_SV39:
    return RISCV_SV39_LEVELS;
#endif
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
