/*
 * SPDX-FileCopyrightText: 2026 ECOS Team <ecos-all@ict.ac.cn>
 *
 * SPDX-License-Identifier: MulanPSL-2.0
 */

#ifndef RVISS_CPU_CSR_STATE_H
#define RVISS_CPU_CSR_STATE_H

#include <autoconf.h>
#include <common.h>

enum { CPU_PMP_ENTRIES = 16 };

typedef struct {
  uint64_t low;
  uint64_t high; /* Exclusive. */
  uint8_t cfg;
} PmpRange;

typedef struct {
  uint8_t pmpcfg[CPU_PMP_ENTRIES];
  word_t pmpaddr[CPU_PMP_ENTRIES];

  /* Derived from the CSRs in priority order. Reset leaves all entries OFF. */
  PmpRange ranges[CPU_PMP_ENTRIES];
  unsigned range_count;
} PmpState;

#ifdef CONFIG_RV_ZIHPM
enum { CPU_HPM_FIRST = 3, CPU_HPM_COUNT = 32 - CPU_HPM_FIRST };
typedef struct {
  reg_t counter[CPU_HPM_COUNT];
  reg_t event[CPU_HPM_COUNT];
  /* Derived when a selector changes, indexed by privilege encoding. */
  uint32_t active[4];
} HpmState;
#endif

/* Per-hart storage only. Aliases and computed values live in the CSR table. */
typedef struct {
  /* Machine registers, including the backing fields for sstatus/sie/sip. */
  reg_t mhartid;
  reg_t mstatus;
  reg_t medeleg;
  reg_t mideleg;
  reg_t mie;
  reg_t mtvec;
  reg_t mcounteren;
  reg_t menvcfg;
  reg_t mscratch;
  reg_t mepc;
  reg_t mcause;
  reg_t mtval;
  reg_t mip; /* Software-pending bits only. */

  /* Machine counters. Zicntr exposes aliases; Zihpm adds counters 3-31. */
  reg_t mcountinhibit;
  reg_t mcycle;
  reg_t minstret;
#ifdef CONFIG_RV_ZIHPM
  HpmState hpm;
#endif

  /* Supervisor registers with their own storage. */
  reg_t stvec;
  reg_t scounteren;
  reg_t senvcfg;
#ifdef CONFIG_RV_SSTC
  reg_t stimecmp; /* Sstc */
#endif
  reg_t sscratch;
  reg_t sepc;
  reg_t scause;
  reg_t stval;
  reg_t satp;

  /* F: fflags and frm share this field. */
  reg_t fcsr;

#ifdef CONFIG_RV_PMP
  PmpState pmp;
#endif
} CsrState;

#endif /* RVISS_CPU_CSR_STATE_H */
