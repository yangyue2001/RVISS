/*
 * SPDX-FileCopyrightText: 2026 ECOS Team <ecos-all@ict.ac.cn>
 *
 * SPDX-License-Identifier: MulanPSL-2.0
 */

#ifndef RVISS_RISCV64_MMU_HOST_TLB_H
#define RVISS_RISCV64_MMU_HOST_TLB_H

#include "prepare.h"

#ifdef CONFIG_RV_SOFT_TLB
/* Use the page offset bits for generation[11:4], MXR, SUM and privilege.
 * Translation and PMP changes invalidate all three banks together. */
static inline word_t host_tlb_tag(const RiscvTlbState *tlb,
                                  const MmuRequest *req) {
  _Static_assert(RISCV_PAGE_SHIFT == 12 && PRV_M == 3, "HostTLB tag layout");
  const word_t page = vaddr_bits(req->vaddr) & ~(RISCV_PAGE_SIZE - 1);
  return page | (tlb->generation << 4) | (req->mxr << 3) | (req->sum << 2) |
         req->privilege;
}

static inline HostTlbEntry *host_tlb_slot(RiscvTlbState *tlb,
                                          const MmuRequest *req) {
  const word_t vpn = vaddr_bits(req->vaddr) >> RISCV_PAGE_SHIFT;
  if (req->type == kMemIFetch)
    return &tlb->instruction[vpn % ARRLEN(tlb->instruction)];
  if (req->type == kMemRead)
    return &tlb->load[vpn % ARRLEN(tlb->load)];
  return &tlb->store[vpn % ARRLEN(tlb->store)];
}

/* Callers check alignment and that the access fits in one page. */
static inline const HostTlbEntry *host_tlb_lookup(RiscvTlbState *tlb,
                                                  const MmuRequest *req) {
  const HostTlbEntry *entry = host_tlb_slot(tlb, req);
  return entry->tag == host_tlb_tag(tlb, req) ? entry : NULL;
}

/* A successful access authorizes only its span. Reject non-direct mappings
 * before probing the full page; a failed probe only prevents caching. */
static inline void host_tlb_try_fill(RiscvTlbState *tlb, const MmuRequest *req,
                                     const MmuResult *translated,
                                     const MemTarget *target) {
  if (!mmu_default_memory_type(translated))
    return;
  const bool write = req->type == kMemWrite;
  if (write ? !mem_target_write_view(target) : !mem_target_read_view(target))
    return;

  const word_t base = paddr_bits(translated->paddr) & ~(RISCV_PAGE_SIZE - 1);
  MemTarget page;
  if (mmu_prepare_physical(req, paddr_from_bits(base), RISCV_PAGE_SIZE,
                           kRamOnly, &page)
          .exception)
    return;

  Assert(page.region == target->region, "HostTLB page and span disagree");
  HostTlbEntry entry = {.tag = host_tlb_tag(tlb, req)};
  if (write)
    entry.write = mem_target_write_view(&page);
  else
    entry.read = mem_target_read_view(&page);
  *host_tlb_slot(tlb, req) = entry;
}
#endif

#endif /* RVISS_RISCV64_MMU_HOST_TLB_H */
