/*
 * SPDX-FileCopyrightText: 2026 ECOS Team <ecos-all@ict.ac.cn>
 *
 * SPDX-License-Identifier: MulanPSL-2.0
 */

#ifndef RVISS_RISCV64_CSR_PRIV_M_H
#define RVISS_RISCV64_CSR_PRIV_M_H

#include "csr/internal.h"
#include "encoding.h"
#include "trap.h"
#include <autoconf.h>

/* Bits of mstatus writable through sstatus. */
#define MSTATUS_S_WRITE_MASK                                                   \
  (MSTATUS_SIE | MSTATUS_SPIE | MSTATUS_SPP | MSTATUS_FS | MSTATUS_SUM |       \
   MSTATUS_MXR)
#define MSTATUS_WRITE_MASK                                                     \
  (MSTATUS_S_WRITE_MASK | MSTATUS_MIE | MSTATUS_MPIE | MSTATUS_MPP |           \
   MSTATUS_MPRV | MSTATUS_TVM | MSTATUS_TW | MSTATUS_TSR)
#define MSTATUS_READ_MASK                                                      \
  (MSTATUS_WRITE_MASK | MSTATUS_UXL | MSTATUS_SXL | MSTATUS_SD)
/* Zicboz, Svpbmt and Sstc are unimplemented. Their enable bits read zero. */
#define MENVCFG_MASK MENVCFG_FIOM

#define MEDELEG_READ_MASK                                                      \
  ((1ull << EXCP_INST_ADDR_MIS) | (1ull << EXCP_INST_ACCESS_FAULT) |           \
   (1ull << EXCP_ILLEGAL_INST) | (1ull << EXCP_BREAKPOINT) |                   \
   (1ull << EXCP_LOAD_ADDR_MIS) | (1ull << EXCP_LOAD_ACCESS_FAULT) |           \
   (1ull << EXCP_STORE_AMO_ADDR_MIS) | (1ull << EXCP_STORE_AMO_ACCESS_FAULT) | \
   (1ull << EXCP_U_ECALL) | (1ull << EXCP_S_ECALL) |                           \
   (1ull << EXCP_INST_PAGE_FAULT) | (1ull << EXCP_LOAD_PAGE_FAULT) |           \
   (1ull << EXCP_STORE_AMO_PAGE_FAULT))
#define MEDELEG_WRITE_MASK MEDELEG_READ_MASK
#define MIDELEG_READ_MASK (MIP_SSIP | MIP_STIP | MIP_SEIP)
#define MIDELEG_WRITE_MASK MIDELEG_READ_MASK
#define MIE_READ_MASK                                                          \
  (MIP_SSIP | MIP_MSIP | MIP_STIP | MIP_MTIP | MIP_SEIP | MIP_MEIP)
#define MIE_WRITE_MASK MIE_READ_MASK

#define MIP_READ_MASK MIE_READ_MASK
#define MIP_WRITE_MASK (MIP_SSIP | MIP_STIP | MIP_SEIP)

#ifdef CONFIG_RV_ZICNTR
#define MCOUNTEREN_MASK (MCOUNTEREN_CY | MCOUNTEREN_TM | MCOUNTEREN_IR)
#else
#define MCOUNTEREN_MASK 0
#endif

#define MCOUNTINHIBIT_READ_MASK (MCOUNTINHIBIT_CY | MCOUNTINHIBIT_IR)
#define MCOUNTINHIBIT_WRITE_MASK MCOUNTINHIBIT_READ_MASK

word_t csr_read_mstatus(CpuState *hart, const CsrDesc *csr);
void csr_write_mstatus(CpuState *hart, const CsrDesc *csr, word_t value);
void csr_init_mstatus(CpuState *hart, const CsrDesc *csr);
void csr_write_mcause(CpuState *hart, const CsrDesc *csr, word_t value);
word_t csr_read_mip(CpuState *hart, const CsrDesc *csr);
word_t csr_read_pmp(CpuState *hart, const CsrDesc *csr);
void csr_write_pmp(CpuState *hart, const CsrDesc *csr, word_t value);
word_t csr_read_misa(CpuState *hart, const CsrDesc *csr);

#endif
