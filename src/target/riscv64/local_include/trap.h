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

/* A synchronous exception to deliver at the instruction boundary. Reporting
 * one does not enter the trap handler or modify any architectural state. */
typedef struct {
  bool exception;
  Exception cause;
  word_t tval;
} TrapResult;

static inline TrapResult trap_none(void) { return (TrapResult){0}; }

static inline TrapResult trap_exception(Exception cause, word_t tval) {
  return (TrapResult){.exception = true, .cause = cause, .tval = tval};
}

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
vaddr_t riscv_raise_trap(CpuArchState *arch, word_t cause, vaddr_t epc,
                         word_t tval);

/* WFI wakes on individually enabled interrupts, even with xIE clear. */
static inline word_t riscv_pending_intr(const CpuState *hart) {
  const word_t enabled = hart->arch.csr.mie;
  return enabled ? cpu_read_mip(hart) & enabled : 0;
}

/* Select the highest-priority eligible interrupt from a nonempty sample. */
word_t riscv_query_intr(const CpuArchState *arch, word_t pending);

#endif /* RVISS_RISCV64_TRAP_H */
