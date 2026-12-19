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

/* The CSR handlers and physical protection checks share this storage. */
typedef struct {
  uint8_t pmpcfg[CPU_PMP_ENTRIES];
  word_t pmpaddr[CPU_PMP_ENTRIES];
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
  /* Machine */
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
  reg_t mcountinhibit;
  reg_t mcycle;
  reg_t minstret;
#ifdef CONFIG_RV_ZIHPM
  HpmState hpm;
#endif

  /* Supervisor */
  reg_t stvec;
  reg_t scounteren;
#ifdef CONFIG_RV_HAS_SENVCFG
  reg_t senvcfg;
#endif
#ifdef CONFIG_RV_SSTC
  reg_t stimecmp;
#endif
  reg_t sscratch;
  reg_t sepc;
  reg_t scause;
  reg_t stval;
  reg_t satp;

  /* Floating-point */
  reg_t fcsr;

#ifdef CONFIG_RV_PMP
  PmpState pmp;
#endif
} CsrState;

#endif /* RVISS_CPU_CSR_STATE_H */
