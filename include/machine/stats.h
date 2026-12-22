/*
 * SPDX-FileCopyrightText: 2026 ECOS Team <ecos-all@ict.ac.cn>
 *
 * SPDX-License-Identifier: MulanPSL-2.0
 */

#ifndef RVISS_MACHINE_STATS_H
#define RVISS_MACHINE_STATS_H

#include <stdint.h>

/* Independent of the guest-writable mtime, mcycle and minstret counters. */
typedef struct {
  uint64_t ticks;   /* Logical board time */
  uint64_t retired; /* Instructions retired */
} MachineStats;

#endif /* RVISS_MACHINE_STATS_H */
