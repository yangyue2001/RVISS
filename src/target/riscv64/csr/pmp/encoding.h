/*
 * SPDX-FileCopyrightText: 2026 ECOS Team <ecos-all@ict.ac.cn>
 *
 * SPDX-License-Identifier: MulanPSL-2.0
 */

#ifndef RVISS_RISCV64_CSR_PMP_ENCODING_H
#define RVISS_RISCV64_CSR_PMP_ENCODING_H

enum {
  PMP_READ = 1 << 0,
  PMP_WRITE = 1 << 1,
  PMP_EXEC = 1 << 2,
  PMP_AMATCH_SHIFT = 3,
  PMP_AMATCH = 3 << PMP_AMATCH_SHIFT,
  PMP_LOCK = 1 << 7
};

/* Encoded values of pmpcfg.A, ready to compare with cfg & PMP_AMATCH. */
enum {
  PMP_AMATCH_OFF = 0,
  PMP_AMATCH_TOR = 1 << PMP_AMATCH_SHIFT,
  PMP_AMATCH_NA4 = 2 << PMP_AMATCH_SHIFT,
  PMP_AMATCH_NAPOT = 3 << PMP_AMATCH_SHIFT
};

#define PMPADDR_SHIFT 2
#define PMP_NA4_BYTES (1u << PMPADDR_SHIFT)
#define PMPADDR_ADDR_RV64 ((1ull << 54) - 1) /* paddr[55:2], bits 53:0 */

#endif
