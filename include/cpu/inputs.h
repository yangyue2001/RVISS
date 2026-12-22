/*
 * SPDX-FileCopyrightText: 2026 ECOS Team <ecos-all@ict.ac.cn>
 *
 * SPDX-License-Identifier: MulanPSL-2.0
 */

#ifndef RVISS_CPU_INPUTS_H
#define RVISS_CPU_INPUTS_H

#include <stdbool.h>
#include <stdint.h>

/* Board sample for one tick. SEIP here excludes the software-pending bit. */
typedef struct {
  uint64_t time;
  bool msip;
  bool mtip;
  bool meip;
  bool seip;
} HartInputs;

#endif /* RVISS_CPU_INPUTS_H */
