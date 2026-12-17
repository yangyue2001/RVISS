/*
 * SPDX-FileCopyrightText: 2026 ECOS Team <ecos-all@ict.ac.cn>
 *
 * SPDX-License-Identifier: MulanPSL-2.0
 */

#ifndef RVISS_RISCV64_MMU_H
#define RVISS_RISCV64_MMU_H

#include "csr/priv-s/encoding.h"
#include "mmu/encoding.h"
#include <autoconf.h>
#include <common/types.h>

/* CSR writes and page walks share this check. Bare returns 0; unsupported modes
 * return -1. */
static inline int satp_paging_levels(reg_t satp) {
  switch (satp & SATP64_MODE) {
  case SATP64_MODE_BARE:
    return 0;
#ifdef CONFIG_RV_SV39
  case SATP64_MODE_SV39:
    return RISCV_SV39_LEVELS;
#endif
#ifdef CONFIG_RV_SV48
  case SATP64_MODE_SV48:
    return RISCV_SV48_LEVELS;
#endif
  default:
    return -1;
  }
}

#endif
