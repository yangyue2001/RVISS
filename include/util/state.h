/*
 * SPDX-FileCopyrightText: 2026 ECOS Team <ecos-all@ict.ac.cn>
 *
 * SPDX-License-Identifier: MulanPSL-2.0
 */

#ifndef RVISS_UTIL_STATE_H
#define RVISS_UTIL_STATE_H

#include <common.h>

/* 仿真器整体的运行状态（客户机状态在 target 的 CPU_state 里） */

typedef enum {
  SIM_RUNNING = 0,
  SIM_STOPPED, /* 用户暂停/debugger 返回 */
  SIM_ABORTED, /* 内部错误 */
} sim_state_t;

typedef struct {
  sim_state_t state;
  vaddr_t halt_pc;
} SimState;

extern SimState sim;

static inline bool sim_running(void) { return sim.state == SIM_RUNNING; }

void sim_reset(void);
int sim_exit_code(void);

#endif /* RVISS_UTIL_STATE_H */
