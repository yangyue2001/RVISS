/*
 * SPDX-FileCopyrightText: 2026 ECOS Team <ecos-all@ict.ac.cn>
 *
 * SPDX-License-Identifier: MulanPSL-2.0
 */

#include "mmu.h"

#include "access.h"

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

MmuResult riscv_mmu_translate(CpuState *hart, const MmuRequest *req) {
  Assert(hart != NULL && req != NULL, "riscv_mmu_translate: null argument");
  const int levels = satp_paging_levels(hart->csr.satp);
  if (levels <= 0)
    return mmu_result_fault(mem_page_fault(req->type), req->vaddr);
  const unsigned va_bits = RISCV_PAGE_SHIFT + levels * RISCV_VPN_BITS;
  const uint64_t bits = vaddr_bits(req->vaddr);
  if (bits != (uint64_t)SEXT(bits, va_bits))
    return mmu_result_fault(mem_page_fault(req->type), req->vaddr);

  const word_t ppn_mask = (UINT64_C(1) << RISCV_PPN_BITS) - 1;
  const word_t vpn_mask = (UINT64_C(1) << RISCV_VPN_BITS) - 1;
  paddr_t table =
      paddr_from_bits((hart->csr.satp & ppn_mask) << RISCV_PAGE_SHIFT);

  for (int level = levels - 1; level >= 0; level--) {
    unsigned shift = RISCV_PAGE_SHIFT + (unsigned)level * RISCV_VPN_BITS;
    word_t vpn = (bits >> shift) & vpn_mask;
    paddr_t pte_addr = paddr_add(table, vpn * RISCV_PTE_BYTES);
    word_t pte = 0;
    if (!riscv_read_pte(hart, pte_addr, &pte)) {
      return mmu_result_fault(mem_access_fault(req->type), req->vaddr);
    }

    bool reserved = (pte & PTE_V) == 0 ||
                    ((pte & PTE_R) == 0 && (pte & PTE_W) != 0) ||
                    (pte & (PTE_RESERVED | PTE_PBMT | PTE_N)) != 0;
    if (reserved)
      return mmu_result_fault(mem_page_fault(req->type), req->vaddr);

    word_t ppn = pte_ppn(pte);
    // Check non-leaf PTEs before descending to the next level.
    if ((pte & (PTE_R | PTE_X)) == 0) {
      if (level == 0 || (pte & (PTE_U | PTE_A | PTE_D)) != 0) {
        return mmu_result_fault(mem_page_fault(req->type), req->vaddr);
      }
      table = paddr_from_bits(ppn << RISCV_PAGE_SHIFT);
    } else {
      // U-mode can only access user pages. S-mode cannot fetch from them.
      // SUM controls S-mode loads and stores to user pages.
      bool user_page = (pte & PTE_U) != 0;
      if (req->privilege == PRV_U) {
        if (!user_page)
          return mmu_result_fault(mem_page_fault(req->type), req->vaddr);
      } else if (user_page && (req->type == kMemIFetch || !req->sum)) {
        return mmu_result_fault(mem_page_fault(req->type), req->vaddr);
      }

      // Check leaf permissions.
      const bool writes = mem_access_is_write(req->type);
      bool permitted;
      if (req->type == kMemIFetch)
        permitted = (pte & PTE_X) != 0;
      else if (writes)
        permitted = (pte & PTE_W) != 0;
      else
        permitted = (pte & PTE_R) != 0 || (req->mxr && (pte & PTE_X) != 0);

      if (!permitted)
        return mmu_result_fault(mem_page_fault(req->type), req->vaddr);

      word_t dropped = (word_t)level * RISCV_VPN_BITS;
      word_t low_mask = dropped == 0 ? 0 : (UINT64_C(1) << dropped) - 1;
      if ((ppn & low_mask) != 0) {
        return mmu_result_fault(mem_page_fault(req->type), req->vaddr);
      }

      /* Without Svadu, a missing A bit or a store without D causes a page
       * fault. Leave the PTE unchanged. */
      word_t needed = PTE_A | (writes ? PTE_D : 0);
      if ((pte & needed) != needed) {
        return mmu_result_fault(mem_page_fault(req->type), req->vaddr);
      }

      word_t page_off = bits & (RISCV_PAGE_SIZE - 1);
      paddr_t translated =
          paddr_from_bits(((ppn | ((bits >> RISCV_PAGE_SHIFT) & low_mask))
                           << RISCV_PAGE_SHIFT) |
                          page_off);
      return mmu_result_paddr(translated);
    }
  }
  return mmu_result_fault(mem_page_fault(req->type), req->vaddr);
}
