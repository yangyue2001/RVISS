/*
 * SPDX-FileCopyrightText: 2026 ECOS Team <ecos-all@ict.ac.cn>
 *
 * SPDX-License-Identifier: MulanPSL-2.0
 */

#ifndef RVISS_HOST_MONITOR_H
#define RVISS_HOST_MONITOR_H

#include <host/run.h>

RunReason monitor_run(void);
RunReason monitor_execute(uint64_t budget);
RunReason ui_mainloop(void);

#endif /* RVISS_HOST_MONITOR_H */
