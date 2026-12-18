/*
 * SPDX-FileCopyrightText: 2026 ECOS Team <ecos-all@ict.ac.cn>
 *
 * SPDX-License-Identifier: MulanPSL-2.0
 */

#ifndef RVISS_CPU_CSR_STATE_H
#define RVISS_CPU_CSR_STATE_H

#include <common.h>

enum { CPU_PMP_ENTRIES = 16 };

/* The CSR handlers and physical protection checks share this storage. */
typedef struct {
  uint8_t pmpcfg[CPU_PMP_ENTRIES];
  word_t pmpaddr[CPU_PMP_ENTRIES];
} PmpState;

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

  /* Supervisor */
  reg_t stvec;
  reg_t scounteren;
  reg_t sscratch;
  reg_t sepc;
  reg_t scause;
  reg_t stval;
  reg_t satp;

  /* Floating-point */
  reg_t fcsr;

  /* Each RV64 pmpcfg CSR packs eight per-entry configuration bytes. */
  PmpState pmp;
} CsrState;

#endif /* RVISS_CPU_CSR_STATE_H */
