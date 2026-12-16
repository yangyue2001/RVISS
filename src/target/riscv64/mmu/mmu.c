/*
 * SPDX-FileCopyrightText: 2026 ECOS Team <ecos-all@ict.ac.cn>
 *
 * SPDX-License-Identifier: MulanPSL-2.0
 */

#include "mmu.h"

#include "mmu/encoding.h"
#include <memory/paddr.h>

#include "access.h"

/*
 * 运行时按 satp.MODE 选择 Sv39、Sv48 或 Sv57。三级都是 9 位索引。
 * 页表项是 S 模式的物理访问：检查 PMP，并且必须落在 RAM。失败按原访问
 * 报告 access fault，而不是页表自己的 load/store fault。
 */

_Static_assert(RISCV_SV39_LEVELS* RISCV_VPN_BITS + RISCV_PAGE_SHIFT ==
                   RISCV_SV39_VA_BITS,
               "Sv39 width");
_Static_assert(RISCV_SV48_LEVELS* RISCV_VPN_BITS + RISCV_PAGE_SHIFT ==
                   RISCV_SV48_VA_BITS,
               "Sv48 width");
_Static_assert(RISCV_SV57_LEVELS* RISCV_VPN_BITS + RISCV_PAGE_SHIFT ==
                   RISCV_SV57_VA_BITS,
               "Sv57 width");
_Static_assert(RISCV_PPN_BITS + RISCV_PAGE_SHIFT == RISCV_PA_BITS, "PA width");

static inline int paging_levels(reg_t satp) {
  reg_t mode = satp & SATP64_MODE;
  int level = 0;
  if (satp_mode_is_sv39(mode)) {
    level = RISCV_SV39_LEVELS;
  }
  if (satp_mode_is_sv48(mode)) {
    level = RISCV_SV48_LEVELS;
  }
  if (satp_mode_is_sv57(mode)) {
    level = RISCV_SV57_LEVELS;
  }
  return level;
}

static bool read_pte(CpuState* hart, paddr_t pte_addr, word_t* value) {
  MemResult result = riscv_paddr_access(hart, pte_addr, RISCV_PTE_BYTES,
                                        kMemPteRead, PRV_S, 0, true);
  if (result.exception) return false;
  *value = result.data;
  return true;
}

static word_t pte_ppn(word_t pte) {
  return (pte & PTE_PPN) >> RISCV_PTE_PPN_SHIFT;
}

MmuResult riscv_mmu_translate(CpuState* hart, const MmuRequest* req) {
  Assert(hart != NULL && req != NULL, "riscv_mmu_translate 参数为空");
  int levels = paging_levels(hart->csr.satp);

  const word_t ppn_mask = (UINT64_C(1) << RISCV_PPN_BITS) - 1;
  const word_t vpn_mask = (UINT64_C(1) << RISCV_VPN_BITS) - 1;
  paddr_t table =
      paddr_from_bits((hart->csr.satp & ppn_mask) << RISCV_PAGE_SHIFT);

  for (int level = levels - 1; level >= 0; level--) {
    unsigned shift = RISCV_PAGE_SHIFT + (unsigned)level * RISCV_VPN_BITS;
    word_t vpn = (vaddr_bits(req->vaddr) >> shift) & vpn_mask;
    paddr_t pte_addr = paddr_add(table, vpn * RISCV_PTE_BYTES);
    word_t pte = 0;
    if (!read_pte(hart, pte_addr, &pte)) {
      return mmu_result_fault(mem_access_fault(req->type), req->vaddr);
    }

    bool reserved = (pte & PTE_V) == 0 ||
                    ((pte & PTE_R) == 0 && (pte & PTE_W) != 0) ||
                    (pte & (PTE_RESERVED | PTE_PBMT | PTE_N)) != 0;
    if (reserved)
      return mmu_result_fault(mem_page_fault(req->type), req->vaddr);

    word_t ppn = pte_ppn(pte);
    // 是否是leaf pte 如果是non leaf 检查是否是合格的non leaf pte
    if ((pte & (PTE_R | PTE_X)) == 0) {
      if (level == 0 || (pte & (PTE_U | PTE_A | PTE_D)) != 0) {
        return mmu_result_fault(mem_page_fault(req->type), req->vaddr);
      }
      table = paddr_from_bits(ppn << RISCV_PAGE_SHIFT);
    } else {
      // 防止用户态访问非用户page，  地址翻译， 不是s态就是u态，
      // 防止s态在u取指令 sum 控制 s态load/store 用户page
      bool user_page = (pte & PTE_U) != 0;
      if (req->privilege == PRV_U) {
        if (!user_page)
          return mmu_result_fault(mem_page_fault(req->type), req->vaddr);
      } else if (user_page && (req->type == kMemIFetch || !req->sum)) {
        return mmu_result_fault(mem_page_fault(req->type), req->vaddr);
      }

      // 权限检查
      bool permitted = false;
      if (req->type == kMemIFetch)
        permitted = (pte & PTE_X) != 0;
      else if (req->type == kMemRead)
        permitted = (pte & PTE_R) != 0 || (req->mxr && (pte & PTE_X) != 0);
      else if (req->type == kMemWrite || req->type == kMemAmo)
        permitted = (pte & PTE_W) != 0;
      else
        permitted = false;

      if (!permitted)
        return mmu_result_fault(mem_page_fault(req->type), req->vaddr);

      word_t dropped = (word_t)level * RISCV_VPN_BITS;
      word_t low_mask = dropped == 0 ? 0 : (UINT64_C(1) << dropped) - 1;
      if ((ppn & low_mask) != 0) {
        return mmu_result_fault(mem_page_fault(req->type), req->vaddr);
      }

      /* Svadu 才硬件置 A/D。未实现时，缺 A 或 store 缺 D 报 page fault，不改
       * PTE。 */
      bool writes = req->type == kMemWrite || req->type == kMemAmo;
      word_t needed = PTE_A | (writes ? PTE_D : 0);
      if ((pte & needed) != needed) {
        return mmu_result_fault(mem_page_fault(req->type), req->vaddr);
      }

      word_t vaddr = vaddr_bits(req->vaddr);
      word_t page_off = vaddr & (RISCV_PAGE_SIZE - 1);
      paddr_t translated =
          paddr_from_bits(((ppn | ((vaddr >> RISCV_PAGE_SHIFT) & low_mask))
                           << RISCV_PAGE_SHIFT) |
                          page_off);
      return mmu_result_paddr(translated);
    }
  }
  return mmu_result_fault(mem_page_fault(req->type), req->vaddr);
}
