/*
 * SPDX-FileCopyrightText: 2026 ECOS Team <ecos-all@ict.ac.cn>
 *
 * SPDX-License-Identifier: MulanPSL-2.0
 */

#ifndef RVISS_HOST_MONITOR_H
#define RVISS_HOST_MONITOR_H

#include <stdbool.h>
#include <machine/run.h>

int monitor_run(int argc, char* argv[]);
RunReason monitor_execute(uint64_t budget);
bool ui_mainloop(void);
/* 调试器允许从信号处理函数置位；运行循环在 tick 边界消费请求。 */
void host_set_pause_request(bool requested);
RunResult host_run_steps(uint64_t budget);

#endif /* RVISS_HOST_MONITOR_H */
