/*
 * SPDX-FileCopyrightText: 2026 ECOS Team <ecos-all@ict.ac.cn>
 *
 * SPDX-License-Identifier: MulanPSL-2.0
 */

#ifndef RVISS_CPU_TLB_STATE_H
#define RVISS_CPU_TLB_STATE_H

#include <autoconf.h>

#ifdef CONFIG_RV_SOFT_TLB
#include <cpu/page_mapping.h>

typedef struct {
  uint64_t tag; /* VPN + 1; zero denotes an empty slot. */
  PageMapping mapping;
} RiscvTlbEntry;

typedef struct {
  RiscvTlbEntry instruction[256];
  RiscvTlbEntry data[1024];
} RiscvTlbState;
#endif

#endif /* RVISS_CPU_TLB_STATE_H */
