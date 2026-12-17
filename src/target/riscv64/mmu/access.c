/*
 * SPDX-FileCopyrightText: 2026 ECOS Team <ecos-all@ict.ac.cn>
 *
 * SPDX-License-Identifier: MulanPSL-2.0
 */

#include "access.h"

#include <autoconf.h>

#include "mmu.h"
#include "pmp.h"

static bool load_store_misaligned_native(void) {
#ifdef CONFIG_RV_MISALIGNED_NATIVE
  return true;
#else
  return false;
#endif
}

static bool guest_len_ok(size_t len) {
  return len == 1 || len == 2 || len == 4 || len == 8;
}

static bool paging_enabled(const CpuState *hart, Priv privilege) {
  return privilege != PRV_M &&
         (hart->csr.satp & SATP64_MODE) != SATP64_MODE_BARE;
}

static MmuResult resolve_paddr(CpuState *hart, vaddr_t vaddr,
                               MemAccessType type, Priv privilege) {
  if (!paging_enabled(hart, privilege))
    return mmu_result_paddr(paddr_from_bits(vaddr_bits(vaddr)));

#ifdef CONFIG_RV_SV39
  const MmuRequest request = {
      .vaddr = vaddr,
      .type = type,
      .privilege = privilege,
      .mxr = (hart->csr.mstatus & MSTATUS_MXR) != 0,
      .sum = (hart->csr.mstatus & MSTATUS_SUM) != 0,
  };
  return riscv_mmu_translate(hart, &request);
#else
  return mmu_result_fault(mem_page_fault(type), vaddr);
#endif
}

/* MMIO requires aligned, ordinary loads or stores. Devices check register
 * width. Use the original access alignment, even for a fragment split across
 * pages. */
static bool pma_allows(PmaType pma, MemAccessType type, bool misaligned) {
  if (pma == PMA_MEMORY)
    return true;
  return pma == PMA_MMIO && !misaligned &&
         (type == kMemRead || type == kMemWrite);
}

static bool prepare_physical(CpuState *hart, paddr_t addr, size_t len,
                             MemAccessType type, Priv privilege,
                             bool misaligned, MemTarget *target) {
  return riscv_pmp_check(hart, addr, len, type, privilege) &&
         paddr_prepare(addr, len, target) &&
         pma_allows(target->region->pma, type, misaligned) &&
         (!mem_access_is_write(type) || mem_target_writable(target));
}

#ifdef CONFIG_RV_SV39
bool riscv_read_pte(CpuState *hart, paddr_t addr, word_t *value) {
  MemTarget target;
  uint8_t bytes[RISCV_PTE_BYTES];
  if (!prepare_physical(hart, addr, sizeof(bytes), kMemPteRead, PRV_S, false,
                        &target) ||
      !mem_target_read(&target, bytes))
    return false;
  *value = load_le_word(bytes, sizeof(bytes));
  return true;
}
#endif

/* Translate each span once. Report its starting virtual address on failure. */
static MemResult prepare_span(CpuState *hart, vaddr_t addr, size_t len,
                              MemAccessType type, Priv privilege,
                              bool misaligned, MemTarget *target) {
  const MmuResult translated = resolve_paddr(hart, addr, type, privilege);
  if (translated.exception)
    return mem_result_fault(translated.cause, translated.tval);
  if (!prepare_physical(hart, translated.paddr, len, type, privilege,
                        misaligned, target))
    return mem_result_fault(mem_access_fault(type), vaddr_bits(addr));
  return mem_result_ok();
}

MemResult riscv_atomic_prepare(CpuState *hart, vaddr_t addr, size_t len,
                               MemAccessType type, MemTarget *target) {
  Assert(type == kMemLr || type == kMemSc || type == kMemAmo,
         "invalid atomic access type");
  Assert(len == 4 || len == 8 || len == 16, "invalid atomic access size");
  if (!vaddr_aligned(addr, len))
    return mem_result_fault(mem_misaligned_fault(type), vaddr_bits(addr));
  return prepare_span(hart, addr, len, type, riscv_effective_data_priv(hart),
                      false, target);
}

static MemResult transfer(const MemTarget *target, vaddr_t addr,
                          MemAccessType type, word_t data) {
  uint8_t bytes[sizeof(word_t)];
  if (target->len > sizeof(bytes))
    return mem_result_fault(mem_access_fault(type), vaddr_bits(addr));
  if (type == kMemWrite) {
    store_le_word(bytes, target->len, data);
    if (mem_target_write(target, bytes))
      return mem_result_ok();
  } else if (mem_target_read(target, bytes)) {
    return mem_result_data(load_le_word(bytes, target->len));
  }
  return mem_result_fault(mem_access_fault(type), vaddr_bits(addr));
}

/* Pages may be noncontiguous. Check both before writing either. */
static MemResult access_cross_page(CpuState *hart, vaddr_t addr, size_t len,
                                   MemAccessType type, word_t data,
                                   Priv privilege, size_t first_len) {
  const vaddr_t next = vaddr_add(addr, first_len);
  MemTarget first, second;
  MemResult check =
      prepare_span(hart, addr, first_len, type, privilege, true, &first);
  if (check.exception)
    return check;
  check =
      prepare_span(hart, next, len - first_len, type, privilege, true, &second);
  if (check.exception)
    return check;

  const unsigned shift = first_len * 8;
  const MemResult low = transfer(&first, addr, type, data);
  if (low.exception)
    return low;
  const MemResult high = transfer(&second, next, type, data >> shift);
  if (high.exception || type == kMemWrite)
    return high;
  return mem_result_data(low.data | (high.data << shift));
}

MemResult riscv_vaddr_access(CpuState *hart, vaddr_t addr, size_t len,
                             MemAccessType type, word_t write_data,
                             Priv privilege) {
  Assert(hart != NULL, "riscv_vaddr_access: missing hart");
  Assert(guest_len_ok(len), "riscv_vaddr_access: length must be 1, 2, 4 or 8");
  Assert(type == kMemIFetch || type == kMemRead || type == kMemWrite,
         "invalid ordinary access type");

  const bool misaligned = !vaddr_aligned(addr, len);
  if (misaligned) {
    if (type == kMemIFetch || !load_store_misaligned_native())
      return mem_result_fault(mem_misaligned_fault(type), vaddr_bits(addr));
    const size_t remaining =
        RISCV_PAGE_SIZE - (vaddr_bits(addr) & (RISCV_PAGE_SIZE - 1));
    if (len > remaining && paging_enabled(hart, privilege))
      return access_cross_page(hart, addr, len, type, write_data, privilege,
                               remaining);
  }

  MemTarget target;
  MemResult check =
      prepare_span(hart, addr, len, type, privilege, misaligned, &target);
  if (check.exception)
    return check;
  return transfer(&target, addr, type, write_data);
}
