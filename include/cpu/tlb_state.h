/*
 * SPDX-FileCopyrightText: 2026 ECOS Team <ecos-all@ict.ac.cn>
 *
 * SPDX-License-Identifier: MulanPSL-2.0
 */

#ifndef RVISS_CPU_TLB_STATE_H
#define RVISS_CPU_TLB_STATE_H

#include <autoconf.h>

#ifdef CONFIG_RV_SOFT_TLB
#include <stdint.h>

typedef struct {
  uint64_t tag; /* Virtual page and access context. Zero is invalid. */
  union {
    const uint8_t *read; /* Instruction or load. */
    uint8_t *write;
  };
} HostTlbEntry;

typedef struct {
  uint8_t generation;
  HostTlbEntry instruction[256];
  HostTlbEntry load[4096];
  HostTlbEntry store[4096];
} RiscvTlbState;
#endif

#endif /* RVISS_CPU_TLB_STATE_H */
