/*
 * SPDX-FileCopyrightText: 2026 ECOS Team <ecos-all@ict.ac.cn>
 *
 * SPDX-License-Identifier: MulanPSL-2.0
 */

#ifndef RVISS_CPU_CSR_STATE_H
#define RVISS_CPU_CSR_STATE_H

#include <common.h>

enum { CPU_PMP_ENTRIES = 16 };

typedef struct CSR {
#define CSR_REG(name, ...) reg_t name;
#define CSR(...)
#include "../../src/target/riscv64/csr/all.def"
#undef CSR
#undef CSR_REG

  /* Each RV64 pmpcfg CSR packs eight per-entry configuration bytes. */
  uint8_t pmpcfg[CPU_PMP_ENTRIES];
  word_t pmpaddr[CPU_PMP_ENTRIES];
} CSR;

#endif /* RVISS_CPU_CSR_STATE_H */
