/*
 * SPDX-FileCopyrightText: 2026 ECOS Team <ecos-all@ict.ac.cn>
 *
 * SPDX-License-Identifier: MulanPSL-2.0
 */

#include "access.h"

#include <autoconf.h>

#include "csr/priv-m/encoding.h"
#include "mmu.h"
#include "mmu/encoding.h"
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

static size_t page_remaining(vaddr_t addr) {
  return RISCV_PAGE_SIZE - (vaddr_bits(addr) & (RISCV_PAGE_SIZE - 1));
}

static MmuRequest access_request(const CpuState *hart, vaddr_t vaddr,
                                 MemAccessType type) {
  const word_t status = hart->csr.mstatus;
  Priv privilege = hart->priv;
  if (type != kMemIFetch && privilege == PRV_M && (status & MSTATUS_MPRV))
    privilege = (Priv)BITS(status, MSTATUS_MPP_HIGH, MSTATUS_MPP_LOW);
  return (MmuRequest){
      .vaddr = vaddr,
      .type = type,
      .privilege = privilege,
      .satp = hart->csr.satp,
      .mxr = (status & MSTATUS_MXR) != 0,
      .sum = (status & MSTATUS_SUM) != 0,
#ifdef CONFIG_RV_SVPBMT
      .pbmte = (hart->csr.menvcfg & MENVCFG_PBMTE) != 0,
#endif
#ifdef CONFIG_RV_PMP
      .pmp = &hart->csr.pmp,
#endif
  };
}

/* Internal caller contract. Guest alignment faults are handled separately. */
static bool valid_span(const MmuRequest *req, size_t len, AccessPolicy policy) {
  if (!len || len > RISCV_PAGE_SIZE)
    return false;
  if (policy == kMisalignedScalar) {
    /* A fragment can be aligned or have a non-power-of-two length. */
    return load_store_misaligned_native() && req->type != kMemIFetch &&
           len <= sizeof(word_t) &&
           (len <= page_remaining(req->vaddr) || mmu_paging_levels(req) <= 0);
  }
  if (len & (len - 1))
    return false;
  return policy == kRamOnly ||
         (policy == kAllowMmio && req->type != kMemIFetch) ||
         (policy == kAmo && req->type == kMemWrite);
}

MemResult riscv_access_prepare(const CpuState *hart, vaddr_t addr, size_t len,
                               MemAccessType type, AccessPolicy policy,
                               MemTarget *target) {
  Assert(hart != NULL, "riscv_access_prepare: missing hart");
  Assert(target != NULL, "riscv_access_prepare: missing target output");
  Assert(type == kMemIFetch || type == kMemRead || type == kMemWrite,
         "invalid access type");
  const MmuRequest req = access_request(hart, addr, type);
  Assert(valid_span(&req, len, policy), "invalid access span or policy");

  if (policy != kMisalignedScalar && !vaddr_aligned(addr, len))
    return mem_result_fault(mem_misaligned_fault(type), vaddr_bits(addr));

  const MmuResult translated = riscv_mmu_translate(&req);
  if (translated.exception)
    return mem_result_fault(translated.cause, translated.tval);

  const word_t va = vaddr_bits(addr);
#ifdef CONFIG_RV_SVPBMT
  /* LR/SC requires reservable RAM but does not use the AMO policy. */
  if ((policy == kAmo && translated.pbmt != kPbmtPma) ||
      (policy == kMisalignedScalar && translated.pbmt == kPbmtIo))
    return mem_result_fault(mem_access_fault(type), va);
#endif
  const paddr_t pa = translated.paddr;
  if (!riscv_pmp_check(req.pmp, pa, len, type, req.privilege) ||
      (policy == kAmo &&
       !riscv_pmp_check(req.pmp, pa, len, kMemRead, req.privilege)))
    return mem_result_fault(mem_access_fault(type), va);

  MemTarget resolved;
  if (!paddr_prepare(pa, len, &resolved) ||
      (resolved.region->pma != PMA_MEMORY &&
       !(policy == kAllowMmio && resolved.region->pma == PMA_MMIO)) ||
      (type == kMemWrite && !mem_target_writable(&resolved)))
    return mem_result_fault(mem_access_fault(type), va);

  *target = resolved;
  return mem_result_ok();
}

static MemResult transfer(CpuState *hart, const MemTarget *target, vaddr_t addr,
                          MemAccessType type, word_t data) {
  uint8_t bytes[sizeof(word_t)];
  if (!target->len || target->len > sizeof(bytes))
    panic("transfer: invalid scalar span length %zu", target->len);
  if (type == kMemWrite) {
    store_le_word(bytes, target->len, data);
    if (riscv_store_target(hart, target, bytes))
      return mem_result_ok();
  } else if (mem_target_read(target, bytes)) {
    return mem_result_data(load_le_word(bytes, target->len));
  }
  return mem_result_fault(mem_access_fault(type), vaddr_bits(addr));
}

/* Pages may be noncontiguous. Check both before writing either. */
static MemResult access_cross_page(CpuState *hart, vaddr_t addr, size_t len,
                                   MemAccessType type, word_t data,
                                   size_t first_len) {
  const vaddr_t next = vaddr_add(addr, first_len);
  MemTarget first, second;
  MemResult check = riscv_access_prepare(hart, addr, first_len, type,
                                         kMisalignedScalar, &first);
  if (check.exception)
    return check;
  check = riscv_access_prepare(hart, next, len - first_len, type,
                               kMisalignedScalar, &second);
  if (check.exception)
    return check;

  const unsigned shift = first_len * 8;
  const MemResult low = transfer(hart, &first, addr, type, data);
  if (low.exception)
    return low;
  const MemResult high = transfer(hart, &second, next, type, data >> shift);
  if (high.exception || type == kMemWrite)
    return high;
  return mem_result_data(low.data | (high.data << shift));
}

MemResult riscv_vaddr_access(CpuState *hart, vaddr_t addr, size_t len,
                             MemAccessType type, word_t write_data) {
  Assert(hart != NULL, "riscv_vaddr_access: missing hart");
  Assert(guest_len_ok(len), "riscv_vaddr_access: length must be 1, 2, 4 or 8");

  AccessPolicy policy = type == kMemIFetch ? kRamOnly : kAllowMmio;
  if (load_store_misaligned_native() && type != kMemIFetch &&
      !vaddr_aligned(addr, len)) {
    policy = kMisalignedScalar;
    const size_t remaining = page_remaining(addr);
    if (len > remaining) {
      const MmuRequest req = access_request(hart, addr, type);
      if (mmu_paging_levels(&req) > 0)
        return access_cross_page(hart, addr, len, type, write_data, remaining);
    }
  }

  MemTarget target;
  const MemResult check =
      riscv_access_prepare(hart, addr, len, type, policy, &target);
  if (check.exception)
    return check;
  return transfer(hart, &target, addr, type, write_data);
}
