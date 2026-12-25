/*
 * SPDX-FileCopyrightText: 2026 ECOS Team <ecos-all@ict.ac.cn>
 *
 * SPDX-License-Identifier: MulanPSL-2.0
 */

#include "mmu.h"
#include <autoconf.h>

#include "encoding.h"
#include "pmp.h"
#include <memory/paddr.h>
#ifdef CONFIG_RV_SOFT_TLB

static RiscvTlbEntry *tlb_slot(RiscvTlbState *tlb, MemAccessType type,
                               uint64_t vpn) {
  if (type == kMemIFetch)
    return &tlb->instruction[vpn % ARRLEN(tlb->instruction)];
  return &tlb->data[vpn % ARRLEN(tlb->data)];
}
#endif

/*
 * satp.MODE selects Sv39 or Sv48. Each page-table index is 9 bits.
 * PTE reads are S-mode physical accesses subject to PMP and restricted
 * to RAM. Report access faults using the original instruction's access type.
 */

_Static_assert(RISCV_SV39_LEVELS *RISCV_VPN_BITS + RISCV_PAGE_SHIFT ==
                   RISCV_SV39_VA_BITS,
               "Sv39 width");
_Static_assert(RISCV_SV48_LEVELS *RISCV_VPN_BITS + RISCV_PAGE_SHIFT ==
                   RISCV_SV48_VA_BITS,
               "Sv48 width");
_Static_assert(RISCV_PPN_BITS + RISCV_PAGE_SHIFT == RISCV_PA_BITS, "PA width");

static word_t pte_ppn(word_t pte) {
  return (pte & PTE_PPN) >> RISCV_PTE_PPN_SHIFT;
}

static bool read_pte(const PmpTable *pmp, paddr_t addr, word_t *value) {
  MemTarget target;
  uint8_t bytes[RISCV_PTE_BYTES];
  if (!riscv_pmp_check(pmp, addr, sizeof(bytes), PMP_READ, PRV_S) ||
      !paddr_prepare(addr, sizeof(bytes), &target) ||
      target.region->pma != PMA_MEMORY || !mem_target_read(&target, bytes))
    return false;
  *value = load_le_word(bytes, sizeof(bytes));
  return true;
}

/* A cached leaf conveys no authority beyond its PTE. Re-evaluate the
 * current effective mode, SUM, MXR and access type on every use. */
static bool leaf_permitted(const MmuRequest *req, uint8_t permissions) {
  const bool user_page = (permissions & PTE_U) != 0;
  if (req->privilege == PRV_U) {
    if (!user_page)
      return false;
  } else if (user_page && (req->type == kMemIFetch || !req->sum)) {
    return false;
  }

  /* Svade: fault instead of setting A or D. */
  if (!(permissions & PTE_A))
    return false;
  if (req->type == kMemIFetch)
    return (permissions & PTE_X) != 0;
  if (req->type == kMemWrite)
    return (permissions & (PTE_W | PTE_D)) == (PTE_W | PTE_D);
  return (permissions & PTE_R) != 0 || (req->mxr && (permissions & PTE_X) != 0);
}

static MmuResult translate_leaf(const MmuRequest *req,
                                const PageMapping *leaf) {
  if (!leaf_permitted(req, leaf->permissions))
    return mmu_result_fault(mem_page_fault(req->type), req->vaddr);

  const word_t offset = vaddr_bits(req->vaddr) & (RISCV_PAGE_SIZE - 1);
  MmuResult result = mmu_result_paddr(paddr_add(leaf->pa_base, offset));
#ifdef CONFIG_RV_SVPBMT
  result.pbmt = leaf->pbmt;
#endif
  return result;
}

static TrapResult mmu_walk(const MmuRequest *req, int levels,
                           PageMapping *mapping) {
  const word_t va = vaddr_bits(req->vaddr);
  const word_t vpn = va >> RISCV_PAGE_SHIFT;
  word_t reserved_mask = PTE_RESERVED;
#ifdef CONFIG_RV_SVPBMT
  if (!req->pbmte)
    reserved_mask |= PTE_PBMT;
#endif

  const word_t ppn_mask = (UINT64_C(1) << RISCV_PPN_BITS) - 1;
  const word_t vpn_mask = (UINT64_C(1) << RISCV_VPN_BITS) - 1;
  paddr_t table = paddr_from_bits((req->satp & ppn_mask) << RISCV_PAGE_SHIFT);

  for (int level = levels - 1; level >= 0; level--) {
    const unsigned shift = (unsigned)level * RISCV_VPN_BITS;
    const word_t index = (vpn >> shift) & vpn_mask;
    paddr_t pte_addr = paddr_add(table, index * RISCV_PTE_BYTES);
    word_t pte = 0;
    if (!read_pte(req->pmp, pte_addr, &pte)) {
      return trap_exception(mem_access_fault(req->type), va);
    }

    if ((pte & PTE_V) == 0 || (pte & (PTE_R | PTE_W)) == PTE_W ||
        (pte & reserved_mask) != 0)
      return trap_exception(mem_page_fault(req->type), va);

    word_t ppn = pte_ppn(pte);
    // Check non-leaf PTEs before descending to the next level.
    if ((pte & (PTE_R | PTE_X)) == 0) {
      if (level == 0 || (pte & PTE_NONLEAF_RESERVED_MASK) != 0) {
        return trap_exception(mem_page_fault(req->type), va);
      }
      table = paddr_from_bits(ppn << RISCV_PAGE_SHIFT);
      continue;
    }

    /* Validate the leaf encoding and superpage alignment. */
#ifdef CONFIG_RV_SVPBMT
    if ((pte & PTE_PBMT) == PTE_PBMT)
      return trap_exception(mem_page_fault(req->type), va);
#endif
    /* Resolve the selected 4 KiB page, keeping its own PTE attributes. */
    const word_t low_mask = (UINT64_C(1) << shift) - 1;
    if (ppn & low_mask)
      return trap_exception(mem_page_fault(req->type), va);
    ppn |= vpn & low_mask;
#ifdef CONFIG_RV_SVNAPOT
    if (pte & PTE_N) {
      if (level != 0 || (ppn & NAPOT_64K_MASK) != NAPOT_64K_PPN)
        return trap_exception(mem_page_fault(req->type), va);
      ppn = (ppn & ~NAPOT_64K_MASK) | (vpn & NAPOT_64K_MASK);
    }
#endif

    *mapping = (PageMapping){
        .pa_base = paddr_from_bits(ppn << RISCV_PAGE_SHIFT),
        .permissions = pte & PTE_PERMISSIONS,
#ifdef CONFIG_RV_SVPBMT
        .pbmt = (Pbmt)((pte & PTE_PBMT) >> PTE_PBMT_SHIFT),
#endif
    };
    return trap_none();
  }
  return trap_exception(mem_page_fault(req->type), va);
}

MmuResult riscv_mmu_translate(const MmuRequest *req) {
  Assert(req != NULL, "riscv_mmu_translate: null request");
  const int levels = mmu_paging_levels(req);
  if (levels == 0)
    return mmu_result_paddr(paddr_from_bits(vaddr_bits(req->vaddr)));
  if (levels < 0)
    return mmu_result_fault(mem_page_fault(req->type), req->vaddr);
  const unsigned va_bits = RISCV_PAGE_SHIFT + levels * RISCV_VPN_BITS;
  const uint64_t bits = vaddr_bits(req->vaddr);
  if (bits != (uint64_t)SEXT(bits, va_bits))
    return mmu_result_fault(mem_page_fault(req->type), req->vaddr);

#ifdef CONFIG_RV_SOFT_TLB
  Assert(req->tlb != NULL, "riscv_mmu_translate: missing hart TLB");
  const word_t vpn = bits >> RISCV_PAGE_SHIFT;
  /* The page offset was removed, so even the largest VPN can add one. */
  const word_t tag = vpn + 1;
  RiscvTlbEntry *slot = tlb_slot(req->tlb, req->type, vpn);
  if (slot->tag == tag)
    return translate_leaf(req, &slot->mapping);
#endif

  PageMapping mapping;
  const TrapResult walk = mmu_walk(req, levels, &mapping);
  if (walk.exception)
    return mmu_result_fault(walk.cause, req->vaddr);
  const MmuResult result = translate_leaf(req, &mapping);
#ifdef CONFIG_RV_SOFT_TLB
  if (!result.exception)
    *slot = (RiscvTlbEntry){.tag = tag, .mapping = mapping};
#endif
  return result;
}
