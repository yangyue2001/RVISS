/*
 * SPDX-FileCopyrightText: 2026 ECOS Team <ecos-all@ict.ac.cn>
 *
 * SPDX-License-Identifier: MulanPSL-2.0
 */

#ifndef RVISS_HOST_MONITOR_H
#define RVISS_HOST_MONITOR_H

#include <stdbool.h>
#include <stdint.h>

int monitor_run(int argc, char* argv[]);
bool ui_mainloop(void);
bool host_run_steps(uint64_t budget);

#endif /* RVISS_HOST_MONITOR_H */
