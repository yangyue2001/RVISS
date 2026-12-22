/*
 * SPDX-FileCopyrightText: 2026 ECOS Team <ecos-all@ict.ac.cn>
 *
 * SPDX-License-Identifier: MulanPSL-2.0
 */

#ifndef RVISS_HOST_RUN_H
#define RVISS_HOST_RUN_H

#include <machine/stats.h>
#include <stdbool.h>
#include <stdint.h>

typedef enum {
  RUN_BUDGET_EXHAUSTED, /* Tick budget spent; resumable */
  RUN_HALTED,           /* Board shutdown; reinitialize to resume */
  RUN_PAUSED,           /* Pause requested; resumable */
  RUN_MISMATCH,         /* Reference diverged; inspect only */
  RUN_ERROR,            /* Host error, not a guest exception */
} RunReason;

typedef struct {
  RunReason reason;
  MachineStats stats; /* Delta for this call */
} RunResult;

RunResult host_run_steps(uint64_t budget);
/* Signal handlers may request a pause. The loop handles it between ticks. */
void host_set_pause_request(bool requested);
/* Stop after the current instruction if a host callback failed. */
void host_request_error(void);

#endif /* RVISS_HOST_RUN_H */
