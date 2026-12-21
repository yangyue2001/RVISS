/*
 * SPDX-FileCopyrightText: 2026 ECOS Team <ecos-all@ict.ac.cn>
 *
 * SPDX-License-Identifier: MulanPSL-2.0
 */

#ifndef RVISS_RISCV64_CSR_PRIV_M_MASKS_H
#define RVISS_RISCV64_CSR_PRIV_M_MASKS_H

#include "encoding.h"
#include "trap.h" // IWYU pragma: keep (EXCP_* in MCAUSE_EXC_MASK)
#include <autoconf.h>

/* misa is fixed for the build. Only the full Zba/Zbb/Zbs set reports B. */
#ifdef CONFIG_RV_HAS_B
#define MISA_B_MASK MISA_B
#else
#define MISA_B_MASK 0
#endif
#define MISA_VALUE                                                             \
  (MISA_MXL_64 | MISA_I | MISA_M | MISA_A | MISA_F | MISA_D | MISA_C |         \
   MISA_S | MISA_U | MISA_B_MASK)

/* MPP=U, FS/VS/XS=Off. UXL and SXL are fixed at 64. */
#define MSTATUS_RESET (MSTATUS_UXL_64 | MSTATUS_SXL_64)

/* Bits of mstatus writable through sstatus. */
#define MSTATUS_S_WRITE_MASK                                                   \
  (MSTATUS_SIE | MSTATUS_SPIE | MSTATUS_SPP | MSTATUS_FS | MSTATUS_SUM |       \
   MSTATUS_MXR)
#define MSTATUS_WRITE_MASK                                                     \
  (MSTATUS_S_WRITE_MASK | MSTATUS_MIE | MSTATUS_MPIE | MSTATUS_MPP |           \
   MSTATUS_MPRV | MSTATUS_TVM | MSTATUS_TW | MSTATUS_TSR)
#define MSTATUS_READ_MASK                                                      \
  (MSTATUS_WRITE_MASK | MSTATUS_UXL | MSTATUS_SXL | MSTATUS_SD)

/* Both envcfg registers share the cache-block controls. */
#ifdef CONFIG_RV_ZICBOM
#define ENVCFG_BOM_MASK (ENVCFG_CBIE | ENVCFG_CBCFE)
#else
#define ENVCFG_BOM_MASK 0
#endif
#ifdef CONFIG_RV_ZICBOZ
#define ENVCFG_BOZ_MASK ENVCFG_CBZE
#else
#define ENVCFG_BOZ_MASK 0
#endif
#ifdef CONFIG_RV_SVPBMT
#define ENVCFG_PBMT_MASK MENVCFG_PBMTE
#else
#define ENVCFG_PBMT_MASK 0
#endif
#ifdef CONFIG_RV_SSTC
#define ENVCFG_STC_MASK MENVCFG_STCE
#else
#define ENVCFG_STC_MASK 0
#endif
#define ENVCFG_SHARED_MASK (MENVCFG_FIOM | ENVCFG_BOM_MASK | ENVCFG_BOZ_MASK)
#define MENVCFG_MASK (ENVCFG_SHARED_MASK | ENVCFG_PBMT_MASK | ENVCFG_STC_MASK)

#define MCAUSE_EXC_MASK                                                        \
  ((1ull << EXCP_INST_ADDR_MIS) | (1ull << EXCP_INST_ACCESS_FAULT) |           \
   (1ull << EXCP_ILLEGAL_INST) | (1ull << EXCP_BREAKPOINT) |                   \
   (1ull << EXCP_LOAD_ADDR_MIS) | (1ull << EXCP_LOAD_ACCESS_FAULT) |           \
   (1ull << EXCP_STORE_AMO_ADDR_MIS) | (1ull << EXCP_STORE_AMO_ACCESS_FAULT) | \
   (1ull << EXCP_U_ECALL) | (1ull << EXCP_S_ECALL) | (1ull << EXCP_M_ECALL) |  \
   (1ull << EXCP_INST_PAGE_FAULT) | (1ull << EXCP_LOAD_PAGE_FAULT) |           \
   (1ull << EXCP_STORE_AMO_PAGE_FAULT))

/* IALIGN=16 precludes misaligned branch targets. M ECALL originates in M. */
#define MEDELEG_MASK                                                           \
  (MCAUSE_EXC_MASK & ~((1ull << EXCP_INST_ADDR_MIS) | (1ull << EXCP_M_ECALL)))

#ifdef CONFIG_RV_SSCOFPMF
#define LCOFI_MASK MIP_LCOFIP
#else
#define LCOFI_MASK 0
#endif
#define MIDELEG_MASK (MIP_SSIP | MIP_STIP | MIP_SEIP | LCOFI_MASK)
#define MIE_MASK (MIDELEG_MASK | MIP_MSIP | MIP_MTIP | MIP_MEIP)

/* Interrupt numbers match mip bit indices. */
#define MCAUSE_INTR_MASK MIE_MASK

#define MIP_READ_MASK MIE_MASK
#define MIP_WRITE_MASK (MIP_SSIP | MIP_STIP | MIP_SEIP | LCOFI_MASK)

#ifdef CONFIG_RV_ZIHPM
#define HPM_MASK 0xfffffff8ull
#else
#define HPM_MASK 0
#endif
#ifdef CONFIG_RV_ZICNTR
#define MCOUNTEREN_MASK                                                        \
  (MCOUNTEREN_CY | MCOUNTEREN_TM | MCOUNTEREN_IR | HPM_MASK)
#else
#define MCOUNTEREN_MASK 0
#endif
#define MCOUNTINHIBIT_MASK (MCOUNTINHIBIT_CY | MCOUNTINHIBIT_IR | HPM_MASK)

#endif
