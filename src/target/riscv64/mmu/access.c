/*
 * SPDX-FileCopyrightText: 2026 ECOS Team <ecos-all@ict.ac.cn>
 *
 * SPDX-License-Identifier: MulanPSL-2.0
 */

#include "access.h"

#include <autoconf.h>

#include "csr/priv-m/encoding.h"
#include "fetch.h"
#include "mmu.h"
#include "mmu/encoding.h"
#include "pmp.h"

static inline MemResult mem_result_ok(void) { return (MemResult){0}; }
static inline MemResult mem_result_data(word_t data) {
  return (MemResult){.data = data};
}
static inline MemResult mem_result_fault(Exception cause, word_t tval) {
  return (MemResult){.exception = true, .cause = cause, .tval = tval};
}

static inline MmuRequest mmu_request(const CpuState *hart, vaddr_t vaddr,
                                     MemAccessType type) {
  Assert(type == kMemIFetch || type == kMemRead || type == kMemWrite,
         "invalid access type");
  MmuRequest req = {
      .vaddr = vaddr,
      .type = type,
      .privilege = hart->priv,
      .satp = hart->csr.satp,
#ifdef CONFIG_RV_SVPBMT
      .pbmte = (hart->csr.menvcfg & MENVCFG_PBMTE) != 0,
#endif
#ifdef CONFIG_RV_PMP
      .pmp = &hart->csr.pmp,
#endif
  };
  if (type != kMemIFetch) {
    const word_t status = hart->csr.mstatus;
    if (req.privilege == PRV_M && (status & MSTATUS_MPRV))
      req.privilege = (Priv)BITS(status, MSTATUS_MPP_HIGH, MSTATUS_MPP_LOW);
    req.mxr = (status & MSTATUS_MXR) != 0;
    req.sum = (status & MSTATUS_SUM) != 0;
  }
  return req;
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

static size_t page_remaining(vaddr_t addr) {
  return RISCV_PAGE_SIZE - (vaddr_bits(addr) & (RISCV_PAGE_SIZE - 1));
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

static inline TrapResult mmu_prepare_physical(const MmuRequest *req, paddr_t pa,
                                              size_t len, AccessPolicy policy,
                                              MemTarget *target) {
  const MemAccessType type = req->type;
  const word_t va = vaddr_bits(req->vaddr);
  unsigned permissions = type == kMemIFetch ? PMP_EXEC
                         : type == kMemRead ? PMP_READ
                                            : PMP_WRITE;
  if (policy == kAmo)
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

static inline TrapResult mmu_prepare_span(const MmuRequest *req, size_t len,
                                          AccessPolicy policy,
                                          MemTarget *target) {
  Assert(valid_span(req, len, policy), "invalid access span or policy");
  if (policy != kMisalignedScalar && !vaddr_aligned(req->vaddr, len))
    return trap_exception(mem_misaligned_fault(req->type),
                          vaddr_bits(req->vaddr));

  const MmuResult translated = riscv_mmu_translate(req);
  if (translated.exception)
    return trap_exception(translated.cause, translated.tval);

#ifdef CONFIG_RV_SVPBMT
  /* LR/SC requires reservable RAM but does not use the AMO policy. */
  if ((policy == kAmo && translated.pbmt != kPbmtPma) ||
      (policy == kMisalignedScalar && translated.pbmt == kPbmtIo))
    return trap_exception(mem_access_fault(req->type), vaddr_bits(req->vaddr));
#endif
  return mmu_prepare_physical(req, translated.paddr, len, policy, target);
}

TrapResult riscv_access_prepare(const CpuState *hart, vaddr_t addr, size_t len,
                                MemAccessType type, AccessPolicy policy,
                                MemTarget *target) {
  Assert(hart != NULL, "riscv_access_prepare: missing hart");
  Assert(target != NULL, "riscv_access_prepare: missing target output");
  const MmuRequest req = mmu_request(hart, addr, type);
  MemTarget resolved;
  const TrapResult check = mmu_prepare_span(&req, len, policy, &resolved);
  if (!check.exception)
    *target = resolved;
  return check;
}

static MemResult ifetch_halfword(const MmuRequest *req, paddr_t pa) {
  MemTarget target;
  uint8_t bytes[2];
  const TrapResult check =
      mmu_prepare_physical(req, pa, sizeof(bytes), kRamOnly, &target);
  if (check.exception)
    return mem_result_fault(check.cause, check.tval);
  if (!mem_target_read(&target, bytes))
    return mem_result_fault(EXCP_INST_ACCESS_FAULT, vaddr_bits(req->vaddr));
  return mem_result_data(load_le_word(bytes, sizeof(bytes)));
}

static MemResult ifetch_split(MmuRequest req, paddr_t pa) {
  const MemResult low = ifetch_halfword(&req, pa);
  if (low.exception || riscv_is_compressed(low.data))
    return low;

  /* Reuse only the translation, and only within the same page. */
  req.vaddr = vaddr_add(req.vaddr, 2);
  if (vaddr_aligned(req.vaddr, RISCV_PAGE_SIZE)) {
    const MmuResult translated = riscv_mmu_translate(&req);
    if (translated.exception)
      return mem_result_fault(translated.cause, translated.tval);
    pa = translated.paddr;
  } else {
    pa = paddr_add(pa, 2);
  }
  const MemResult high = ifetch_halfword(&req, pa);
  if (high.exception)
    return high;
  return mem_result_data(low.data | (high.data << 16));
}

MemResult riscv_ifetch(const CpuState *hart, vaddr_t pc) {
  Assert(hart != NULL, "riscv_ifetch: missing hart");
  if (!vaddr_aligned(pc, 2))
    return mem_result_fault(EXCP_INST_ADDR_MIS, vaddr_bits(pc));
  const MmuRequest req = mmu_request(hart, pc, kMemIFetch);
  const MmuResult translated = riscv_mmu_translate(&req);
  if (translated.exception)
    return mem_result_fault(translated.cause, translated.tval);

  /* A failed four-byte probe is not a fault: the second halfword may be
   * unnecessary or independently executable under a different PMP entry. */
  const paddr_t pa = translated.paddr;
#ifdef CONFIG_RV_SVPBMT
  if (translated.pbmt != kPbmtPma)
    return ifetch_split(req, pa);
#endif
  MemTarget target;
  if (page_remaining(pc) >= 4 &&
      !mmu_prepare_physical(&req, pa, 4, kRamOnly, &target).exception) {
    const uint8_t *bytes = mem_target_read_view(&target);
    if (bytes)
      return mem_result_data(load_le_word(bytes, 4));
  }
  return ifetch_split(req, pa);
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
  TrapResult check =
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

/* One scalar load or store, including any necessary page split. */
static MemResult riscv_vaddr_access(const CpuState *hart, vaddr_t addr,
                                    size_t len, MemAccessType type,
                                    word_t write_data) {
  Assert(hart != NULL, "riscv_vaddr_access: missing hart");
  Assert(guest_len_ok(len), "riscv_vaddr_access: length must be 1, 2, 4 or 8");

  const MmuRequest req = mmu_request(hart, addr, type);
  AccessPolicy policy = kAllowMmio;
  if (load_store_misaligned_native() && !vaddr_aligned(addr, len)) {
    policy = kMisalignedScalar;
    const size_t remaining = page_remaining(addr);
    if (len > remaining && mmu_paging_levels(&req) > 0)
      return access_cross_page(req, len, write_data, remaining);
  }

  MemTarget target;
  const TrapResult check = mmu_prepare_span(&req, len, policy, &target);
  if (check.exception)
    return mem_result_fault(check.cause, check.tval);
  return transfer(&target, addr, type, write_data);
}

MemResult riscv_load(const CpuState *hart, vaddr_t addr, size_t len) {
  return riscv_vaddr_access(hart, addr, len, kMemRead, 0);
}

MemResult riscv_store(const CpuState *hart, vaddr_t addr, size_t len,
                      word_t data) {
  return riscv_vaddr_access(hart, addr, len, kMemWrite, data);
}
