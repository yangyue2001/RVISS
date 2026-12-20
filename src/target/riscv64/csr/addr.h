/*
 * SPDX-FileCopyrightText: 2026 ECOS Team <ecos-all@ict.ac.cn>
 *
 * SPDX-License-Identifier: MulanPSL-2.0
 */

#ifndef RVISS_RISCV64_CSR_ADDR_H
#define RVISS_RISCV64_CSR_ADDR_H

/* Fixed numbers are available even when the extension is disabled. */
enum {
#define CSR_ADDR_ONLY
#define CSR(id, number, ...) CSR_##id = number,
#include "all.def"
#undef CSR
#undef CSR_ADDR_ONLY

  /* Assigned numbers without a descriptor in RVISS. */
  /* Unprivileged vector CSRs */
  CSR_vstart = 0x008,
  CSR_vxsat = 0x009,
  CSR_vxrm = 0x00A,
  CSR_vcsr = 0x00F,
  CSR_vl = 0xC20,
  CSR_vtype = 0xC21,
  CSR_vlenb = 0xC22,

  /* Unprivileged Zicfiss CSR */
  CSR_ssp = 0x011,

  /* Unprivileged entropy source CSR (Zkr) */
  CSR_seed = 0x015,

  /* Unprivileged Zcmt CSR */
  CSR_jvt = 0x017,

  CSR_scountinhibit = 0x120,
  CSR_scontext = 0x5A8,
  CSR_mseccfg = 0x747,

  /* Machine resumable non-maskable interrupt handling (Smrnmi) */
  CSR_mnscratch = 0x740,
  CSR_mnepc = 0x741,
  CSR_mncause = 0x742,
  CSR_mnstatus = 0x744,

  /* Debug/trace registers shared with Debug Mode (Sdtrig) */
  CSR_tselect = 0x7A0,
  CSR_tdata1 = 0x7A1,
  CSR_tdata2 = 0x7A2,
  CSR_tdata3 = 0x7A3,
  CSR_mcontext = 0x7A8,

  /* Debug Mode registers */
  CSR_dcsr = 0x7B0,
  CSR_dpc = 0x7B1,
  CSR_dscratch0 = 0x7B2,
  CSR_dscratch1 = 0x7B3,
};

#endif /* RVISS_RISCV64_CSR_ADDR_H */
