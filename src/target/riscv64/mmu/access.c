/*
 * SPDX-FileCopyrightText: 2026 ECOS Team <ecos-all@ict.ac.cn>
 *
 * SPDX-License-Identifier: MulanPSL-2.0
 */

#include "access.h"

#include <csr/priv-s/encoding.h>
#include <device/ram.h>
#include <memory/mmu.h>
#include <autoconf.h>

#include <string.h>

#include "mmu.h"
#include "pmp.h"

/* RISC-V owns VA policy and checks PMP before calling the generic PA backend.
 */

bool mem_target_is_ram(const MemTarget* target) {
  return strcmp(target->object->name, RAM_OBJECT_NAME) == 0;
}

static inline bool need_translate(Priv privilege, reg_t satp_mode) {
  return privilege != PRV_M && !satp_mode_is_bare(satp_mode);
}

static inline bool vaddr_is_canonical(vaddr_t vaddr, reg_t satp_mode) {
  const uint64_t bits = vaddr_bits(vaddr);
  return (satp_mode_is_sv39(satp_mode) &&
          bits == (uint64_t)SEXT(bits, RISCV_SV39_VA_BITS)) ||
         (satp_mode_is_sv48(satp_mode) &&
          bits == (uint64_t)SEXT(bits, RISCV_SV48_VA_BITS)) ||
         (satp_mode_is_sv57(satp_mode) &&
          bits == (uint64_t)SEXT(bits, RISCV_SV57_VA_BITS));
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

static MmuResult resolve_paddr(CpuState* hart, vaddr_t vaddr,
                               MemAccessType type, Priv privilege) {
  const reg_t mode = hart->csr.satp & SATP64_MODE;
  if (!need_translate(privilege, mode))
    return mmu_result_paddr(paddr_from_bits(vaddr_bits(vaddr)));
  if (!vaddr_is_canonical(vaddr, mode))
    return mmu_result_fault(mem_page_fault(type), vaddr);

  const MmuRequest request = {
      .vaddr = vaddr,
      .type = type,
      .privilege = privilege,
      .mxr = (hart->csr.mstatus & MSTATUS_MXR) != 0,
      .sum = (hart->csr.mstatus & MSTATUS_SUM) != 0,
  };
  return riscv_mmu_translate(hart, &request);
}

MemResult riscv_paddr_prepare(CpuState* hart, paddr_t addr, size_t len,
                              MemAccessType type, Priv privilege,
                              bool require_ram, MemTarget* target) {
  Assert(hart != NULL && target != NULL, "riscv_paddr_prepare 参数为空");
  if (!riscv_pmp_check(hart, addr, len, type, privilege) ||
      !paddr_prepare(addr, len, target))
    return mem_result_fault(mem_access_fault(type), paddr_bits(addr));

  const bool needs_write = mem_access_is_write(type) || type == kMemAmo;
  if ((require_ram && !mem_target_is_ram(target)) ||
      (needs_write && target->object->write == NULL))
    return mem_result_fault(mem_access_fault(type), paddr_bits(addr));
  return mem_result_ok();
}

MemResult riscv_paddr_access(CpuState* hart, paddr_t addr, size_t len,
                             MemAccessType type, Priv privilege,
                             word_t write_data, bool require_ram) {
  MemTarget target;
  MemResult check = riscv_paddr_prepare(hart, addr, len, type, privilege,
                                        require_ram, &target);
  if (check.exception) return check;

  /* Reuse the span checked above; split accesses can have odd byte counts. */
  uint8_t bytes[sizeof(word_t)];
  if (len > sizeof(bytes))
    return mem_result_fault(mem_access_fault(type), paddr_bits(addr));
  if (mem_access_is_write(type)) {
    store_le_word(bytes, len, write_data);
    if (mem_target_write(&target, bytes)) return mem_result_ok();
  } else if (mem_target_read(&target, bytes)) {
    return mem_result_data(load_le_word(bytes, len));
  }
  return mem_result_fault(mem_access_fault(type), paddr_bits(addr));
}

MemResult riscv_vaddr_prepare(CpuState* hart, vaddr_t addr, size_t len,
                              MemAccessType type, Priv privilege,
                              MemTarget* target) {
  Assert(hart != NULL && target != NULL, "riscv_vaddr_prepare 参数为空");
  Assert(guest_len_ok(len) || len == 16, "riscv_vaddr_prepare 长度非法");
  if (!vaddr_aligned(addr, len))
    return mem_result_fault(mem_misaligned_fault(type), vaddr_bits(addr));
  const MmuResult translated = resolve_paddr(hart, addr, type, privilege);
  if (translated.exception)
    return mem_result_fault(translated.cause, translated.tval);
  MemResult result = riscv_paddr_prepare(hart, translated.paddr, len, type,
                                         privilege, false, target);
  if (result.exception) result.tval = vaddr_bits(addr);
  return result;
}

static MemResult vaddr_unit(CpuState* hart, vaddr_t addr, size_t len,
                            MemAccessType type, word_t write_data,
                            Priv privilege) {
  const MmuResult translated = resolve_paddr(hart, addr, type, privilege);
  if (translated.exception)
    return mem_result_fault(translated.cause, translated.tval);
  MemResult result = riscv_paddr_access(hart, translated.paddr, len, type,
                                        privilege, write_data, false);
  if (result.exception) result.tval = vaddr_bits(addr);
  return result;
}

static void split_misaligned(vaddr_t addr, size_t len, vaddr_t* low_addr,
                             size_t* low_len, vaddr_t* high_addr,
                             size_t* high_len) {
  const uint64_t mask = len - 1;
  const vaddr_t boundary = vaddr_from_bits((vaddr_bits(addr) + mask) & ~mask);
  *low_addr = addr;
  *low_len = (size_t)vaddr_distance(boundary, addr);
  *high_addr = boundary;
  *high_len = len - *low_len;
  Assert(*low_len > 0 && *high_len > 0 && *low_len < len, "非对齐切分失败");
}

static MemResult access_misaligned(CpuState* hart, vaddr_t addr, size_t len,
                                   MemAccessType type, word_t write_data,
                                   Priv privilege) {
  vaddr_t low_addr, high_addr;
  size_t low_len, high_len;
  split_misaligned(addr, len, &low_addr, &low_len, &high_addr, &high_len);

  const word_t low_data = write_data;
  const word_t high_data = write_data >> (low_len * 8);
  const MemResult low =
      vaddr_unit(hart, low_addr, low_len, type, low_data, privilege);
  if (low.exception) return low;
  const MemResult high =
      vaddr_unit(hart, high_addr, high_len, type, high_data, privilege);
  if (high.exception) return high;
  if (mem_access_is_write(type)) return mem_result_ok();
  return mem_result_data(low.data | (high.data << (low_len * 8)));
}

MemResult riscv_vaddr_access(CpuState* hart, vaddr_t addr, size_t len,
                             MemAccessType type, word_t write_data,
                             Priv privilege) {
  Assert(hart != NULL, "riscv_vaddr_access 缺少 hart");
  Assert(guest_len_ok(len), "riscv_vaddr_access 长度必须是 1、2、4 或 8");

  const bool misaligned = !vaddr_aligned(addr, len);
  if (misaligned && (type == kMemIFetch || type == kMemAmo ||
                     !load_store_misaligned_native()))
    return mem_result_fault(mem_misaligned_fault(type), vaddr_bits(addr));
  if (!misaligned)
    return vaddr_unit(hart, addr, len, type, write_data, privilege);
  return access_misaligned(hart, addr, len, type, write_data, privilege);
}
