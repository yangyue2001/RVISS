/*
 * SPDX-FileCopyrightText: 2026 ECOS Team <ecos-all@ict.ac.cn>
 *
 * SPDX-License-Identifier: MulanPSL-2.0
 */

#ifndef RVISS_CPU_CSR_LIST_H
#define RVISS_CPU_CSR_LIST_H

#include <common.h>

#include "../../src/target/riscv64/csr/priv-m/encoding.h"
#include "../../src/target/riscv64/csr/priv-s/encoding.h"
#include "../../src/target/riscv64/csr/priv-u/encoding.h"
#include "../../src/target/riscv64/csr/zicntr/encoding.h"
#include "../../src/target/riscv64/csr/zihpm/encoding.h"

/* Addresses are fixed. csr/all.def lists the CSRs enabled in this build. */
#define CSRS_Unprivileged_Counter_Timers(f)                                    \
  CSRS_Unprivileged_Zicntr(f)                                                  \
  CSRS_Unprivileged_Zihpm(f)

#define CSRS_Unprivileged(f)                                                   \
  CSRS_Unprivileged_FloatingPoint(f)                                           \
  CSRS_Unprivileged_Vector(f)                                                  \
  CSRS_Unprivileged_Zicfiss(f)                                                 \
  CSRS_Unprivileged_Zkr(f)                                                     \
  CSRS_Unprivileged_Zcmt(f)                                                    \
  CSRS_Unprivileged_Counter_Timers(f)

/* CSR addresses from the privileged specification, Vol. II. */
#define CSR_ENUM(name, addr) CSR_##name = addr,
#define CSRS_All(f) CSRS_Unprivileged(f) CSRS_Supervisor(f) CSRS_Machine(f)

enum { MAP(CSRS_All, CSR_ENUM) };

/* Expose uppercase spec names independently of lowercase storage names. */
#define CSR_FFLAGS CSR_fflags
#define CSR_FRM CSR_frm
#define CSR_FCSR CSR_fcsr
#define CSR_SSTATUS CSR_sstatus
#define CSR_SIE CSR_sie
#define CSR_STVEC CSR_stvec
#define CSR_SCOUNTEREN CSR_scounteren
#define CSR_SSCRATCH CSR_sscratch
#define CSR_SEPC CSR_sepc
#define CSR_SCAUSE CSR_scause
#define CSR_STVAL CSR_stval
#define CSR_SIP CSR_sip
#define CSR_SATP CSR_satp
#define CSR_MVENDORID CSR_mvendorid
#define CSR_MARCHID CSR_marchid
#define CSR_MIMPID CSR_mimpid
#define CSR_MHARTID CSR_mhartid
#define CSR_MCONFIGPTR CSR_mconfigptr
#define CSR_MSTATUS CSR_mstatus
#define CSR_MISA CSR_misa
#define CSR_MEDELEG CSR_medeleg
#define CSR_MIDELEG CSR_mideleg
#define CSR_MIE CSR_mie
#define CSR_MTVEC CSR_mtvec
#define CSR_MCOUNTEREN CSR_mcounteren
#define CSR_MSCRATCH CSR_mscratch
#define CSR_MEPC CSR_mepc
#define CSR_MCAUSE CSR_mcause
#define CSR_MTVAL CSR_mtval
#define CSR_MIP CSR_mip
#define CSR_MCYCLE CSR_mcycle
#define CSR_MINSTRET CSR_minstret
#define CSR_MCOUNTINHIBIT CSR_mcountinhibit
#define CSR_CYCLE CSR_cycle
#define CSR_TIME CSR_time
#define CSR_INSTRET CSR_instret
#define CSR_MHPMCOUNTER3 CSR_mhpmcounter3
#define CSR_MHPMEVENT3 CSR_mhpmevent3
#define CSR_PMPCFG0 CSR_pmpcfg0
#define CSR_PMPADDR0 CSR_pmpaddr0

#endif /* RVISS_CPU_CSR_LIST_H */
