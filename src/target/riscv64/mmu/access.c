/*
 * SPDX-FileCopyrightText: 2026 ECOS Team <ecos-all@ict.ac.cn>
 *
 * SPDX-License-Identifier: MulanPSL-2.0
 */

#include "access.h"

#include "host_tlb.h"
#include "prepare.h"

static inline MemResult mem_result_ok(void) { return (MemResult){0}; }
static inline MemResult mem_result_data(word_t data) {
  return (MemResult){.data = data};
}
static inline MemResult mem_result_fault(Exception cause, word_t tval) {
  return (MemResult){.exception = true, .cause = cause, .tval = tval};
}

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

/* Internal caller contract. Guest alignment faults are handled separately. */
static bool valid_span(const MmuRequest *req, size_t len, AccessPolicy policy) {
  if (req->type == kMemIFetch || !len || len > RISCV_PAGE_SIZE)
    return false;
  if (policy == kMisalignedScalar) {
    /* A fragment can be aligned or have a non-power-of-two length. */
    return load_store_misaligned_native() && len <= sizeof(word_t) &&
           (len <= page_remaining(req->vaddr) || mmu_paging_levels(req) <= 0);
  }
  if (len & (len - 1))
    return false;
  return policy == kRamOnly || policy == kAllowMmio ||
         (policy == kAtomicReadWrite && req->type == kMemWrite);
}

/* Keep the translation attributes for a possible scalar HostTLB fill. */
static inline MmuResult mmu_prepare_span(const MmuRequest *req, size_t len,
                                         AccessPolicy policy,
                                         MemTarget *target) {
  Assert(valid_span(req, len, policy), "invalid access span or policy");
  if (policy != kMisalignedScalar && !vaddr_aligned(req->vaddr, len))
    return mmu_result_fault(mem_misaligned_fault(req->type), req->vaddr);

  const MmuResult translated = riscv_mmu_translate(req);
  if (translated.exception)
    return translated;

#ifdef CONFIG_RV_SVPBMT
  /* LR/SC requires reservable RAM but does not use the AMO policy. */
  if ((policy == kAtomicReadWrite && translated.pbmt != kPbmtPma) ||
      (policy == kMisalignedScalar && translated.pbmt == kPbmtIo))
    return mmu_result_fault(mem_access_fault(req->type), req->vaddr);
#endif
  const TrapResult check =
      mmu_prepare_physical(req, translated.paddr, len, policy, target);
  if (check.exception)
    return mmu_result_fault(check.cause, req->vaddr);
  return translated;
}

TrapResult riscv_access_prepare(CpuState *hart, vaddr_t addr, size_t len,
                                DataAccess access, MemTarget *target) {
  static const struct {
    MemAccessType type;
    AccessPolicy policy;
  } rules[] = {
      [kRamRead] = {kMemRead, kRamOnly},
      [kRamWrite] = {kMemWrite, kRamOnly},
      [kAmo] = {kMemWrite, kAtomicReadWrite},
      [kCacheManage] = {kMemRead, kAllowMmio},
  };
  Assert(hart != NULL, "riscv_access_prepare: missing hart");
  Assert(target != NULL, "riscv_access_prepare: missing target output");
  Assert((unsigned)access < ARRLEN(rules), "invalid data operation");
  const MmuRequest req = mmu_request(hart, addr, rules[access].type);
  MemTarget resolved;
  const MmuResult check =
      mmu_prepare_span(&req, len, rules[access].policy, &resolved);
  if (check.exception)
    return trap_exception(check.cause, check.tval);
  *target = resolved;
  return trap_none();
}

static MemResult transfer(const MemTarget *target, vaddr_t addr,
                          MemAccessType type, word_t data) {
  uint8_t bytes[sizeof(word_t)];
  Assert(target->len > 0 && target->len <= sizeof(bytes),
         "invalid scalar span length %zu", target->len);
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
static MemResult access_cross_page(MmuRequest req, size_t len, word_t data,
                                   size_t first_len) {
  const vaddr_t addr = req.vaddr;
  MemTarget first, second;
  MmuResult check =
      mmu_prepare_span(&req, first_len, kMisalignedScalar, &first);
  if (check.exception)
    return mem_result_fault(check.cause, check.tval);
  req.vaddr = vaddr_add(addr, first_len);
  check = mmu_prepare_span(&req, len - first_len, kMisalignedScalar, &second);
  if (check.exception)
    return mem_result_fault(check.cause, check.tval);

  const unsigned shift = first_len * 8;
  const MemResult low = transfer(&first, addr, req.type, data);
  if (low.exception)
    return low;
  const MemResult high = transfer(&second, req.vaddr, req.type, data >> shift);
  if (high.exception || req.type == kMemWrite)
    return high;
  return mem_result_data(low.data | (high.data << shift));
}

/* Handle misses and all misaligned accesses, including page splits. */
static MemResult access_slow(CpuState *hart, vaddr_t addr, size_t len,
                             MemAccessType type, word_t write_data) {
  const MmuRequest req = mmu_request(hart, addr, type);
  AccessPolicy policy = kAllowMmio;
  if (load_store_misaligned_native() && !vaddr_aligned(addr, len)) {
    policy = kMisalignedScalar;
    const size_t remaining = page_remaining(addr);
    if (len > remaining && mmu_paging_levels(&req) > 0)
      return access_cross_page(req, len, write_data, remaining);
  }

  MemTarget target;
  const MmuResult translated = mmu_prepare_span(&req, len, policy, &target);
  if (translated.exception)
    return mem_result_fault(translated.cause, translated.tval);
#ifdef CONFIG_RV_SOFT_TLB
  if (policy == kAllowMmio)
    host_tlb_try_fill(&hart->runtime.tlb, &req, &translated, &target);
#endif
  return transfer(&target, addr, type, write_data);
}

static inline MemResult riscv_vaddr_access(CpuState *hart, vaddr_t addr,
                                           size_t len, MemAccessType type,
                                           word_t write_data) {
  Assert(hart != NULL, "riscv_vaddr_access: missing hart");
  Assert(guest_len_ok(len), "riscv_vaddr_access: length must be 1, 2, 4 or 8");
#ifdef CONFIG_RV_SOFT_TLB
  /* A naturally aligned scalar never spans two pages. Keep the probe local
   * so a hit does not need to materialize a full request for the walker. */
  if (vaddr_aligned(addr, len)) {
    const MmuRequest req = mmu_request(hart, addr, type);
    const HostTlbEntry *hit = host_tlb_lookup(&hart->runtime.tlb, &req);
    if (hit) {
      const size_t offset = vaddr_bits(addr) & (RISCV_PAGE_SIZE - 1);
      if (type == kMemRead)
        return mem_result_data(load_le_word(hit->read + offset, len));
      store_le_word(hit->write + offset, len, write_data);
      return mem_result_ok();
    }
  }
#endif
  return access_slow(hart, addr, len, type, write_data);
}

inline MemResult riscv_load(CpuState *hart, vaddr_t addr, size_t len) {
  return riscv_vaddr_access(hart, addr, len, kMemRead, 0);
}

inline MemResult riscv_store(CpuState *hart, vaddr_t addr, size_t len,
                             word_t data) {
  return riscv_vaddr_access(hart, addr, len, kMemWrite, data);
}
