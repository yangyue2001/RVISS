/*
 * SPDX-FileCopyrightText: 2026 ECOS Team <ecos-all@ict.ac.cn>
 *
 * SPDX-License-Identifier: MulanPSL-2.0
 */

#include "fetch.h"
#include "encoding.h"
#include "mmu/host_tlb.h"
#include "mmu/prepare.h"

static TrapResult fetch_halfword(const MmuRequest *req, paddr_t pa,
                                 uint32_t *raw) {
  MemTarget target;
  uint8_t bytes[2];
  const TrapResult check =
      mmu_prepare_physical(req, pa, sizeof(bytes), kRamOnly, &target);
  if (check.exception)
    return check;
  const uint8_t *view = mem_target_read_view(&target);
  if (!view) {
    if (!mem_target_read(&target, bytes))
      return trap_exception(EXCP_INST_ACCESS_FAULT, vaddr_bits(req->vaddr));
    view = bytes;
  }
  *raw = load_le_word(view, sizeof(bytes));
  return trap_none();
}

static TrapResult fetch_split(MmuRequest req, paddr_t pa, uint32_t *raw) {
  const TrapResult low = fetch_halfword(&req, pa, raw);
  if (low.exception || riscv_is_compressed(*raw))
    return low;

  /* Reuse only the translation, and only within the same page. */
  req.vaddr = vaddr_add(req.vaddr, 2);
  if (vaddr_aligned(req.vaddr, RISCV_PAGE_SIZE)) {
    const MmuResult translated = riscv_mmu_translate(&req);
    if (translated.exception)
      return trap_exception(translated.cause, translated.tval);
    pa = translated.paddr;
  } else {
    pa = paddr_add(pa, 2);
  }
  uint32_t high;
  const TrapResult check = fetch_halfword(&req, pa, &high);
  if (!check.exception)
    *raw |= high << 16;
  return check;
}

static TrapResult fetch_raw(CpuState *hart, vaddr_t pc, FetchedInstr *instr) {
  if (!vaddr_aligned(pc, 2))
    return trap_exception(EXCP_INST_ADDR_MIS, vaddr_bits(pc));
  const MmuRequest req = mmu_request(hart, pc, kMemIFetch);
  const bool same_page = page_remaining(pc) >= 4;
#ifdef CONFIG_RV_SOFT_TLB
  if (same_page) {
    const HostTlbEntry *hit = host_tlb_lookup(&hart->runtime.tlb, &req);
    if (hit) {
      const size_t offset = vaddr_bits(pc) & (RISCV_PAGE_SIZE - 1);
      instr->raw = load_le_word(hit->read + offset, 4);
      instr->cacheable = true;
      return trap_none();
    }
  }
#endif
  const MmuResult translated = riscv_mmu_translate(&req);
  if (translated.exception)
    return trap_exception(translated.cause, translated.tval);

  /* A failed four-byte probe is not a fault: the second halfword may be
   * unnecessary or independently executable under a different PMP entry. */
  const paddr_t pa = translated.paddr;
  MemTarget target;
  if (same_page && mmu_default_memory_type(&translated) &&
      !mmu_prepare_physical(&req, pa, 4, kRamOnly, &target).exception) {
    const uint8_t *bytes = mem_target_read_view(&target);
    if (bytes) {
#ifdef CONFIG_RV_SOFT_TLB
      host_tlb_try_fill(&hart->runtime.tlb, &req, &translated, &target);
#endif
      instr->raw = load_le_word(bytes, 4);
      instr->cacheable = true;
      return trap_none();
    }
  }
  return fetch_split(req, pa, &instr->raw);
}

TrapResult riscv_fetch(CpuState *hart, vaddr_t pc, FetchedInstr *instr) {
  Assert(hart != NULL && instr != NULL, "riscv_fetch: missing hart or output");
  FetchedInstr fetched = {0};
  const TrapResult read = fetch_raw(hart, pc, &fetched);
  if (read.exception)
    return read;

  /* Fetch faults take priority over an unsupported instruction length.
   * Sstvala reports the first ILEN bits in that case. */
  if ((fetched.raw & 0x1f) == 0x1f)
    return trap_exception(EXCP_ILLEGAL_INST, fetched.raw);
  if (riscv_is_compressed(fetched.raw)) {
    fetched.raw = (uint16_t)fetched.raw;
    fetched.length = 2;
  } else {
    fetched.length = 4;
  }
  *instr = fetched;
  return trap_none();
}
