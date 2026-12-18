/*
 * SPDX-FileCopyrightText: 2026 ECOS Team <ecos-all@ict.ac.cn>
 *
 * SPDX-License-Identifier: MulanPSL-2.0
 */

#include "access.h"

#include <autoconf.h>

#include "csr/priv-m/encoding.h"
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
#ifdef CONFIG_RV_PMP
      .pmp = &hart->csr.pmp,
#endif
  };
}

/* Translate each span once. Report its starting virtual address on failure. */
static MmuResult prepare_span(const MmuRequest *req, size_t len,
                              bool allow_mmio, MemTarget *target) {
  const MmuResult translated = riscv_mmu_translate(req);
  if (translated.exception)
    return translated;
  const paddr_t pa = translated.paddr;
  if (!riscv_pmp_check(req->pmp, pa, len, req->type, req->privilege) ||
      !paddr_prepare(pa, len, target) ||
      (target->region->pma != PMA_MEMORY &&
       !(allow_mmio && target->region->pma == PMA_MMIO)) ||
      (req->type == kMemWrite && !mem_target_writable(target)))
    return mmu_result_fault(mem_access_fault(req->type), req->vaddr);
  return translated;
}

static MemResult prepare_atomic(CpuState *hart, vaddr_t addr, size_t len,
                                MemAccessType type, bool read_modify_write,
                                MemTarget *target) {
  Assert(hart != NULL, "prepare_atomic: missing hart");
  Assert(target != NULL, "prepare_atomic: missing target output");
  Assert(type == kMemRead || type == kMemWrite, "invalid atomic access type");
  Assert(len == 4 || len == 8 || len == 16, "invalid atomic access size");
  if (!vaddr_aligned(addr, len))
    return mem_result_fault(mem_misaligned_fault(type), vaddr_bits(addr));
  const MmuRequest req = access_request(hart, addr, type);
  const MmuResult translated = prepare_span(&req, len, false, target);
  if (translated.exception)
    return mem_result_fault(translated.cause, translated.tval);
  if (read_modify_write &&
      !riscv_pmp_check(req.pmp, translated.paddr, len, kMemRead, req.privilege))
    return mem_result_fault(EXCP_STORE_AMO_ACCESS_FAULT, vaddr_bits(addr));
  return mem_result_ok();
}

MemResult riscv_atomic_prepare(CpuState *hart, vaddr_t addr, size_t len,
                               MemAccessType type, MemTarget *target) {
  return prepare_atomic(hart, addr, len, type, false, target);
}

MemResult riscv_amo_prepare(CpuState *hart, vaddr_t addr, size_t len,
                            MemTarget *target) {
  return prepare_atomic(hart, addr, len, kMemWrite, true, target);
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
static MemResult access_cross_page(CpuState *hart, MmuRequest req, size_t len,
                                   word_t data, size_t first_len) {
  const vaddr_t addr = req.vaddr;
  MemTarget first, second;
  MmuResult check = prepare_span(&req, first_len, false, &first);
  if (check.exception)
    return mem_result_fault(check.cause, check.tval);
  req.vaddr = vaddr_add(addr, first_len);
  check = prepare_span(&req, len - first_len, false, &second);
  if (check.exception)
    return mem_result_fault(check.cause, check.tval);

  const unsigned shift = first_len * 8;
  const MemResult low = transfer(hart, &first, addr, req.type, data);
  if (low.exception)
    return low;
  const MemResult high =
      transfer(hart, &second, req.vaddr, req.type, data >> shift);
  if (high.exception || req.type == kMemWrite)
    return high;
  return mem_result_data(low.data | (high.data << shift));
}

MemResult riscv_vaddr_access(CpuState *hart, vaddr_t addr, size_t len,
                             MemAccessType type, word_t write_data) {
  Assert(hart != NULL, "riscv_vaddr_access: missing hart");
  Assert(guest_len_ok(len), "riscv_vaddr_access: length must be 1, 2, 4 or 8");
  Assert(type == kMemIFetch || type == kMemRead || type == kMemWrite,
         "invalid ordinary access type");

  const MmuRequest req = access_request(hart, addr, type);
  const bool misaligned = !vaddr_aligned(addr, len);
  if (misaligned) {
    if (type == kMemIFetch || !load_store_misaligned_native())
      return mem_result_fault(mem_misaligned_fault(type), vaddr_bits(addr));
    const size_t remaining =
        RISCV_PAGE_SIZE - (vaddr_bits(addr) & (RISCV_PAGE_SIZE - 1));
    if (len > remaining && mmu_paging_levels(&req) > 0)
      return access_cross_page(hart, req, len, write_data, remaining);
  }

  MemTarget target;
  const bool allow_mmio = !misaligned && type != kMemIFetch;
  const MmuResult check = prepare_span(&req, len, allow_mmio, &target);
  if (check.exception)
    return mem_result_fault(check.cause, check.tval);
  return transfer(hart, &target, addr, type, write_data);
}
