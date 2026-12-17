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
#include <memory/paddr.h>
#include <trap.h>

/* Keep the original access type for translation, PMP, PMA and exceptions. */
typedef enum {
  kMemIFetch,
  kMemRead,
  kMemWrite,
  kMemLr,
  kMemSc,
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

/* For permissions and faults, treat SC and AMO as stores and LR as a load. */
static inline bool mem_access_is_write(MemAccessType type) {
  return type == kMemWrite || type == kMemSc || type == kMemAmo ||
         type == kMemPteWrite;
}
static inline Exception mem_misaligned_fault(MemAccessType type) {
  if (type == kMemIFetch)
    return EXCP_INST_ADDR_MIS;
  return mem_access_is_write(type) ? EXCP_STORE_AMO_ADDR_MIS
                                   : EXCP_LOAD_ADDR_MIS;
}
static inline Exception mem_access_fault(MemAccessType type) {
  if (type == kMemIFetch)
    return EXCP_INST_ACCESS_FAULT;
  return mem_access_is_write(type) ? EXCP_STORE_AMO_ACCESS_FAULT
                                   : EXCP_LOAD_ACCESS_FAULT;
}
static inline Exception mem_page_fault(MemAccessType type) {
  if (type == kMemIFetch)
    return EXCP_INST_PAGE_FAULT;
  return mem_access_is_write(type) ? EXCP_STORE_AMO_PAGE_FAULT
                                   : EXCP_LOAD_PAGE_FAULT;
}

static inline Priv riscv_effective_data_priv(const CpuState *hart) {
  if (hart->priv == PRV_M && (hart->csr.mstatus & MSTATUS_MPRV))
    return (Priv)BITS(hart->csr.mstatus, 12, 11);
  return hart->priv;
}

MmuResult riscv_mmu_translate(CpuState *hart, const MmuRequest *request);
MemResult riscv_vaddr_access(CpuState *hart, vaddr_t addr, size_t len,
                             MemAccessType type, word_t write_data,
                             Priv privilege);
MemResult riscv_atomic_prepare(CpuState *hart, vaddr_t addr, size_t len,
                               MemAccessType type, MemTarget *target);
bool riscv_read_pte(CpuState *hart, paddr_t addr, word_t *value);

static inline MemResult riscv_ifetch(CpuState *hart, vaddr_t addr, size_t len) {
  return riscv_vaddr_access(hart, addr, len, kMemIFetch, 0, hart->priv);
}
static inline MemResult riscv_load(CpuState *hart, vaddr_t addr, size_t len) {
  return riscv_vaddr_access(hart, addr, len, kMemRead, 0,
                            riscv_effective_data_priv(hart));
}
static inline MemResult riscv_store(CpuState *hart, vaddr_t addr, size_t len,
                                    word_t data) {
  return riscv_vaddr_access(hart, addr, len, kMemWrite, data,
                            riscv_effective_data_priv(hart));
}

#endif /* RVISS_RISCV64_ACCESS_H */
