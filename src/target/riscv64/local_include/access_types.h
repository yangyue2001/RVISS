/*
 * SPDX-FileCopyrightText: 2026 ECOS Team <ecos-all@ict.ac.cn>
 *
 * SPDX-License-Identifier: MulanPSL-2.0
 */

#ifndef RVISS_RISCV64_ACCESS_TYPES_H
#define RVISS_RISCV64_ACCESS_TYPES_H

#include "trap.h"

typedef enum { kMemIFetch, kMemRead, kMemWrite } MemAccessType;

static inline Exception mem_misaligned_fault(MemAccessType type) {
  if (type == kMemIFetch)
    return EXCP_INST_ADDR_MIS;
  return type == kMemWrite ? EXCP_STORE_AMO_ADDR_MIS : EXCP_LOAD_ADDR_MIS;
}
static inline Exception mem_access_fault(MemAccessType type) {
  if (type == kMemIFetch)
    return EXCP_INST_ACCESS_FAULT;
  return type == kMemWrite ? EXCP_STORE_AMO_ACCESS_FAULT
                           : EXCP_LOAD_ACCESS_FAULT;
}
static inline Exception mem_page_fault(MemAccessType type) {
  if (type == kMemIFetch)
    return EXCP_INST_PAGE_FAULT;
  return type == kMemWrite ? EXCP_STORE_AMO_PAGE_FAULT : EXCP_LOAD_PAGE_FAULT;
}

#endif
