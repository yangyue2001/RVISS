/*
 * SPDX-FileCopyrightText: 2026 ECOS Team <ecos-all@ict.ac.cn>
 *
 * SPDX-License-Identifier: MulanPSL-2.0
 */

#ifndef RVISS_RISCV64_TRAP_H
#define RVISS_RISCV64_TRAP_H

#include <common.h>
#include <cpu/interrupt.h>

/* Internal trap interface for this target. */

typedef enum {
  EXCP_INST_ADDR_MIS = 0x00,
  EXCP_INST_ACCESS_FAULT = 0x01,
  EXCP_ILLEGAL_INST = 0x02,
  EXCP_BREAKPOINT = 0x03,
  EXCP_LOAD_ADDR_MIS = 0x04,
  EXCP_LOAD_ACCESS_FAULT = 0x05,
  EXCP_STORE_AMO_ADDR_MIS = 0x06,
  EXCP_STORE_AMO_ACCESS_FAULT = 0x07,
  EXCP_U_ECALL = 0x08,
  EXCP_S_ECALL = 0x09,
  EXCP_M_ECALL = 0x0b,
  EXCP_INST_PAGE_FAULT = 0x0c,
  EXCP_LOAD_PAGE_FAULT = 0x0d,
  EXCP_STORE_AMO_PAGE_FAULT = 0x0f,
} Exception;

/* Enabled interrupt causes, indexed like the corresponding mip bits. */
enum {
  INT_SSI = 1,
  INT_MSI = 3,
  INT_STI = 5,
  INT_MTI = 7,
  INT_SEI = 9,
  INT_MEI = 11,
  INT_LCOFI = 13,
};

/* trap/trap.c: enter a trap and return the handler address. */
vaddr_t riscv_raise_trap(CpuState *hart, word_t cause, vaddr_t epc,
                         word_t tval);

/* trap/intr.c: return the highest-priority eligible interrupt, or zero. */
word_t riscv_query_intr(const CpuState *hart);
/* WFI checks individual interrupt enables, ignoring global enables. */
bool riscv_wait_resume(const CpuState *hart);

#endif /* RVISS_RISCV64_TRAP_H */
