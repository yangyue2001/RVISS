/*
 * SPDX-FileCopyrightText: 2026 ECOS Team <ecos-all@ict.ac.cn>
 *
 * SPDX-License-Identifier: MulanPSL-2.0
 */

#ifndef RVISS_RISCV64_CSR_ADDR_H
#define RVISS_RISCV64_CSR_ADDR_H

/* Fixed CSR numbers. Only entries registered in all.def are accessible. */
enum {
  /* Floating-point */
  CSR_fflags = 0x001,
  CSR_frm = 0x002,
  CSR_fcsr = 0x003,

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

  /* Zicntr */
  CSR_cycle = 0xC00,
  CSR_time = 0xC01,
  CSR_instret = 0xC02,

  /* Zihpm */
  CSR_hpmcounter3 = 0xC03,
  CSR_hpmcounter4 = 0xC04,
  CSR_hpmcounter5 = 0xC05,
  CSR_hpmcounter6 = 0xC06,
  CSR_hpmcounter7 = 0xC07,
  CSR_hpmcounter8 = 0xC08,
  CSR_hpmcounter9 = 0xC09,
  CSR_hpmcounter10 = 0xC0A,
  CSR_hpmcounter11 = 0xC0B,
  CSR_hpmcounter12 = 0xC0C,
  CSR_hpmcounter13 = 0xC0D,
  CSR_hpmcounter14 = 0xC0E,
  CSR_hpmcounter15 = 0xC0F,
  CSR_hpmcounter16 = 0xC10,
  CSR_hpmcounter17 = 0xC11,
  CSR_hpmcounter18 = 0xC12,
  CSR_hpmcounter19 = 0xC13,
  CSR_hpmcounter20 = 0xC14,
  CSR_hpmcounter21 = 0xC15,
  CSR_hpmcounter22 = 0xC16,
  CSR_hpmcounter23 = 0xC17,
  CSR_hpmcounter24 = 0xC18,
  CSR_hpmcounter25 = 0xC19,
  CSR_hpmcounter26 = 0xC1A,
  CSR_hpmcounter27 = 0xC1B,
  CSR_hpmcounter28 = 0xC1C,
  CSR_hpmcounter29 = 0xC1D,
  CSR_hpmcounter30 = 0xC1E,
  CSR_hpmcounter31 = 0xC1F,

  /* Supervisor trap setup */
  CSR_sstatus = 0x100,
  CSR_sie = 0x104,
  CSR_stvec = 0x105,
  CSR_scounteren = 0x106,

  /* Supervisor configuration */
  CSR_senvcfg = 0x10A,

  /* Supervisor counter setup */
  CSR_scountinhibit = 0x120,

  /* Supervisor trap handling */
  CSR_sscratch = 0x140,
  CSR_sepc = 0x141,
  CSR_scause = 0x142,
  CSR_stval = 0x143,
  CSR_sip = 0x144,
  CSR_stimecmp = 0x14D,
  CSR_scountovf = 0xDA0,

  /* Supervisor protection and address translation */
  CSR_satp = 0x180,

  /* Supervisor debug/trace registers */
  CSR_scontext = 0x5A8,

  /* Supervisor state enable registers */
  CSR_sstateen0 = 0x10C,
  CSR_sstateen1 = 0x10D,
  CSR_sstateen2 = 0x10E,
  CSR_sstateen3 = 0x10F,

  /* Machine information */
  CSR_mvendorid = 0xF11,
  CSR_marchid = 0xF12,
  CSR_mimpid = 0xF13,
  CSR_mhartid = 0xF14,
  CSR_mconfigptr = 0xF15,

  /* Machine trap setup */
  CSR_mstatus = 0x300,
  CSR_misa = 0x301,
  CSR_medeleg = 0x302,
  CSR_mideleg = 0x303,
  CSR_mie = 0x304,
  CSR_mtvec = 0x305,
  CSR_mcounteren = 0x306,

  /* Machine trap handling */
  CSR_mscratch = 0x340,
  CSR_mepc = 0x341,
  CSR_mcause = 0x342,
  CSR_mtval = 0x343,
  CSR_mip = 0x344,
  CSR_mtinst = 0x34A,
  CSR_mtval2 = 0x34B,

  /* Machine configuration */
  CSR_menvcfg = 0x30A,
  CSR_mseccfg = 0x747,

#define PMP_CSR(name, addr) CSR_##name = addr,
#include "priv-m/pmp.def"
#undef PMP_CSR

  /* Machine state enable */
  CSR_mstateen0 = 0x30C,
  CSR_mstateen1 = 0x30D,
  CSR_mstateen2 = 0x30E,
  CSR_mstateen3 = 0x30F,

  /* Machine resumable non-maskable interrupt handling (Smrnmi) */
  CSR_mnscratch = 0x740,
  CSR_mnepc = 0x741,
  CSR_mncause = 0x742,
  CSR_mnstatus = 0x744,

  /* Machine counters and timers */
  CSR_mcycle = 0xB00,
  CSR_minstret = 0xB02,
  CSR_mhpmcounter3 = 0xB03,
  CSR_mhpmcounter4 = 0xB04,
  CSR_mhpmcounter5 = 0xB05,
  CSR_mhpmcounter6 = 0xB06,
  CSR_mhpmcounter7 = 0xB07,
  CSR_mhpmcounter8 = 0xB08,
  CSR_mhpmcounter9 = 0xB09,
  CSR_mhpmcounter10 = 0xB0A,
  CSR_mhpmcounter11 = 0xB0B,
  CSR_mhpmcounter12 = 0xB0C,
  CSR_mhpmcounter13 = 0xB0D,
  CSR_mhpmcounter14 = 0xB0E,
  CSR_mhpmcounter15 = 0xB0F,
  CSR_mhpmcounter16 = 0xB10,
  CSR_mhpmcounter17 = 0xB11,
  CSR_mhpmcounter18 = 0xB12,
  CSR_mhpmcounter19 = 0xB13,
  CSR_mhpmcounter20 = 0xB14,
  CSR_mhpmcounter21 = 0xB15,
  CSR_mhpmcounter22 = 0xB16,
  CSR_mhpmcounter23 = 0xB17,
  CSR_mhpmcounter24 = 0xB18,
  CSR_mhpmcounter25 = 0xB19,
  CSR_mhpmcounter26 = 0xB1A,
  CSR_mhpmcounter27 = 0xB1B,
  CSR_mhpmcounter28 = 0xB1C,
  CSR_mhpmcounter29 = 0xB1D,
  CSR_mhpmcounter30 = 0xB1E,
  CSR_mhpmcounter31 = 0xB1F,

  /* Machine counter setup */
  CSR_mcountinhibit = 0x320,
  CSR_mhpmevent3 = 0x323,
  CSR_mhpmevent4 = 0x324,
  CSR_mhpmevent5 = 0x325,
  CSR_mhpmevent6 = 0x326,
  CSR_mhpmevent7 = 0x327,
  CSR_mhpmevent8 = 0x328,
  CSR_mhpmevent9 = 0x329,
  CSR_mhpmevent10 = 0x32A,
  CSR_mhpmevent11 = 0x32B,
  CSR_mhpmevent12 = 0x32C,
  CSR_mhpmevent13 = 0x32D,
  CSR_mhpmevent14 = 0x32E,
  CSR_mhpmevent15 = 0x32F,
  CSR_mhpmevent16 = 0x330,
  CSR_mhpmevent17 = 0x331,
  CSR_mhpmevent18 = 0x332,
  CSR_mhpmevent19 = 0x333,
  CSR_mhpmevent20 = 0x334,
  CSR_mhpmevent21 = 0x335,
  CSR_mhpmevent22 = 0x336,
  CSR_mhpmevent23 = 0x337,
  CSR_mhpmevent24 = 0x338,
  CSR_mhpmevent25 = 0x339,
  CSR_mhpmevent26 = 0x33A,
  CSR_mhpmevent27 = 0x33B,
  CSR_mhpmevent28 = 0x33C,
  CSR_mhpmevent29 = 0x33D,
  CSR_mhpmevent30 = 0x33E,
  CSR_mhpmevent31 = 0x33F,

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
