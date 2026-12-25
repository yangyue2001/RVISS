/*
 * SPDX-FileCopyrightText: 2026 ECOS Team <ecos-all@ict.ac.cn>
 *
 * SPDX-License-Identifier: MulanPSL-2.0
 */

#ifndef RVISS_RISCV64_MMU_PREPARE_H
#define RVISS_RISCV64_MMU_PREPARE_H

#include "csr/priv-m/encoding.h"
#include "mmu.h"
#include "pmp.h"
#include <memory/paddr.h>

typedef enum {
  kRamOnly,
  kAllowMmio,
  kMisalignedScalar, /* A whole misaligned load/store or either fragment. */
  kAtomicReadWrite,
} AccessPolicy;

static inline MmuRequest mmu_request(CpuState *hart, vaddr_t vaddr,
                                     MemAccessType type) {
  Assert(type == kMemIFetch || type == kMemRead || type == kMemWrite,
         "invalid access type");
  const CpuArchState *arch = &hart->arch;
  MmuRequest req = {
      .vaddr = vaddr,
      .type = type,
      .privilege = arch->priv,
      .satp = arch->csr.satp,
#ifdef CONFIG_RV_SOFT_TLB
      .tlb = &hart->runtime.tlb,
#endif
#ifdef CONFIG_RV_SVPBMT
      .pbmte = (arch->csr.menvcfg & MENVCFG_PBMTE) != 0,
#endif
#ifdef CONFIG_RV_PMP
      .pmp = &hart->runtime.pmp,
#endif
  };
  if (type != kMemIFetch) {
    const word_t status = arch->csr.mstatus;
    if (req.privilege == PRV_M && (status & MSTATUS_MPRV))
      req.privilege = (Priv)BITS(status, MSTATUS_MPP_HIGH, MSTATUS_MPP_LOW);
    req.mxr = (status & MSTATUS_MXR) != 0;
    req.sum = (status & MSTATUS_SUM) != 0;
  }
  return req;
}

static inline size_t page_remaining(vaddr_t addr) {
  return RISCV_PAGE_SIZE - (vaddr_bits(addr) & (RISCV_PAGE_SIZE - 1));
}

static inline TrapResult mmu_prepare_physical(const MmuRequest *req, paddr_t pa,
                                              size_t len, AccessPolicy policy,
                                              MemTarget *target) {
  const MemAccessType type = req->type;
  const word_t va = vaddr_bits(req->vaddr);
  unsigned permissions = type == kMemIFetch ? PMP_EXEC
                         : type == kMemRead ? PMP_READ
                                            : PMP_WRITE;
  if (policy == kAtomicReadWrite)
    permissions |= PMP_READ;
  if (!riscv_pmp_check(req->pmp, pa, len, permissions, req->privilege))
    return trap_exception(mem_access_fault(type), va);

  if (!paddr_prepare(pa, len, target) ||
      (target->region->pma != PMA_MEMORY &&
       !(policy == kAllowMmio && target->region->pma == PMA_MMIO)) ||
      (type == kMemWrite && !mem_target_writable(target)))
    return trap_exception(mem_access_fault(type), va);

  return trap_none();
}

#endif /* RVISS_RISCV64_MMU_PREPARE_H */
