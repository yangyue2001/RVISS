/*
 * SPDX-FileCopyrightText: 2026 ECOS Team <ecos-all@ict.ac.cn>
 *
 * SPDX-License-Identifier: MulanPSL-2.0
 */

#ifndef RVISS_HOST_MONITOR_H
#define RVISS_HOST_MONITOR_H

#include <machine/run.h>
#include <stdbool.h>

RunReason monitor_execute(uint64_t budget);
bool ui_mainloop(void);
/* Signal handlers may request a pause. The loop handles it between ticks. */
void host_set_pause_request(bool requested);
/* Stop after the current instruction if a host callback failed. */
void host_request_error(void);
RunResult host_run_steps(uint64_t budget);

#endif /* RVISS_HOST_MONITOR_H */
