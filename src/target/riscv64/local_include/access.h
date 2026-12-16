/*
 * SPDX-FileCopyrightText: 2026 ECOS Team <ecos-all@ict.ac.cn>
 *
 * SPDX-License-Identifier: MulanPSL-2.0
 */

#ifndef RVISS_RISCV64_ACCESS_H
#define RVISS_RISCV64_ACCESS_H

#include <common.h>
#include <cpu/cpu.h>
#include <csr/priv-m/encoding.h>
#include <trap.h>
#include <memory/paddr.h>

/* RISC-V access intent controls translation, PMP, and architectural faults. */
typedef enum {
  kMemIFetch,
  kMemRead,
  kMemWrite,
  kMemAmo,
  kMemPteRead,
  kMemPteWrite,
} MemAccessType;

typedef struct {
  bool exception;
  word_t tval;
  Exception cause;
  word_t data;
} MemResult;

typedef struct {
  vaddr_t vaddr;
  MemAccessType type;
  Priv privilege;
  bool mxr;
  bool sum;
} MmuRequest;

typedef struct {
  bool exception;
  word_t tval;
  Exception cause;
  paddr_t paddr;
} MmuResult;

static inline MemResult mem_result_ok(void) { return (MemResult){0}; }
static inline MemResult mem_result_data(word_t data) {
  return (MemResult){.data = data};
}
static inline MemResult mem_result_fault(Exception cause, word_t tval) {
  return (MemResult){.exception = true, .tval = tval, .cause = cause};
}
static inline MmuResult mmu_result_paddr(paddr_t paddr) {
  return (MmuResult){.paddr = paddr};
}
static inline MmuResult mmu_result_fault(Exception cause, vaddr_t vaddr) {
  return (MmuResult){
      .exception = true, .tval = vaddr_bits(vaddr), .cause = cause};
}

static inline bool mem_access_is_write(MemAccessType type) {
  return type == kMemWrite || type == kMemPteWrite;
}
static inline bool mem_access_is_pte(MemAccessType type) {
  return type == kMemPteRead || type == kMemPteWrite;
}
static inline Exception mem_misaligned_fault(MemAccessType type) {
  switch (type) {
    case kMemIFetch:
      return EXCP_INST_ADDR_MIS;
    case kMemRead:
    case kMemPteRead:
      return EXCP_LOAD_ADDR_MIS;
    case kMemWrite:
    case kMemAmo:
    case kMemPteWrite:
      return EXCP_STORE_AMO_ADDR_MIS;
  }
  panic("unknown memory access type %d", (int)type);
}
static inline Exception mem_access_fault(MemAccessType type) {
  switch (type) {
    case kMemIFetch:
      return EXCP_INST_ACCESS_FAULT;
    case kMemRead:
    case kMemPteRead:
      return EXCP_LOAD_ACCESS_FAULT;
    case kMemWrite:
    case kMemAmo:
    case kMemPteWrite:
      return EXCP_STORE_AMO_ACCESS_FAULT;
  }
  panic("unknown memory access type %d", (int)type);
}
static inline Exception mem_page_fault(MemAccessType type) {
  switch (type) {
    case kMemIFetch:
      return EXCP_INST_PAGE_FAULT;
    case kMemRead:
    case kMemPteRead:
      return EXCP_LOAD_PAGE_FAULT;
    case kMemWrite:
    case kMemAmo:
    case kMemPteWrite:
      return EXCP_STORE_AMO_PAGE_FAULT;
  }
  panic("unknown memory access type %d", (int)type);
}

static inline Priv riscv_effective_data_priv(const CpuState* hart) {
  if (hart->priv == PRV_M && (hart->csr.mstatus & MSTATUS_MPRV))
    return (Priv)BITS(hart->csr.mstatus, 12, 11);
  return hart->priv;
}

MmuResult riscv_mmu_translate(CpuState* hart, const MmuRequest* request);
MemResult riscv_vaddr_access(CpuState* hart, vaddr_t addr, size_t len,
                             MemAccessType type, word_t write_data,
                             Priv privilege);
MemResult riscv_vaddr_prepare(CpuState* hart, vaddr_t addr, size_t len,
                              MemAccessType type, Priv privilege,
                              MemTarget* target);

/* Target policy at a PA boundary, used by the page-table walker. */
MemResult riscv_paddr_access(CpuState* hart, paddr_t addr, size_t len,
                             MemAccessType type, Priv privilege,
                             word_t write_data, bool require_ram);
MemResult riscv_paddr_prepare(CpuState* hart, paddr_t addr, size_t len,
                              MemAccessType type, Priv privilege,
                              bool require_ram, MemTarget* target);
bool mem_target_is_ram(const MemTarget* target);

static inline MemResult riscv_ifetch(CpuState* hart, vaddr_t addr, size_t len) {
  return riscv_vaddr_access(hart, addr, len, kMemIFetch, 0, hart->priv);
}
static inline MemResult riscv_load(CpuState* hart, vaddr_t addr, size_t len) {
  return riscv_vaddr_access(hart, addr, len, kMemRead, 0,
                            riscv_effective_data_priv(hart));
}
static inline MemResult riscv_store(CpuState* hart, vaddr_t addr, size_t len,
                                    word_t data) {
  return riscv_vaddr_access(hart, addr, len, kMemWrite, data,
                            riscv_effective_data_priv(hart));
}

#endif /* RVISS_RISCV64_ACCESS_H */
