/*
 * SPDX-FileCopyrightText: 2026 ECOS Team <ecos-all@ict.ac.cn>
 *
 * SPDX-License-Identifier: MulanPSL-2.0
 */

#ifndef RVISS_MACHINE_RUN_H
#define RVISS_MACHINE_RUN_H

#include <stdint.h>

/* Independent of the guest-writable mtime, mcycle and minstret counters. */
typedef struct {
  uint64_t ticks;   /* Logical board time */
  uint64_t retired; /* Instructions retired */
} MachineStats;

typedef enum {
  RUN_BUDGET_EXHAUSTED, /* Tick budget spent; resumable */
  RUN_HALTED,           /* Board shutdown; reinitialize to resume */
  RUN_PAUSED,           /* Pause requested; resumable */
  RUN_ERROR,            /* Host error, not a guest exception */
} RunReason;

typedef struct {
  RunReason reason;
  MachineStats stats; /* Delta for this call */
} RunResult;

#endif /* RVISS_MACHINE_RUN_H */
