/*
 * SPDX-FileCopyrightText: 2026 ECOS Team <ecos-all@ict.ac.cn>
 *
 * SPDX-License-Identifier: MulanPSL-2.0
 */

#ifndef RVISS_MACHINE_RUN_H
#define RVISS_MACHINE_RUN_H

#include <stdint.h>

/* 模拟器统计独立于客户机可写的 mtime、mcycle、minstret。 */
typedef struct {
  uint64_t ticks;   /* 板级逻辑时间 */
  uint64_t steps;   /* hart 单步次数，包括等待和仅接收中断 */
  uint64_t retired; /* 正常退休的指令数 */
} MachineStats;

typedef enum {
  RUN_BUDGET_EXHAUSTED, /* 本次 tick 预算用尽，可以继续 */
  RUN_HALTED,           /* 板级关机，重新初始化后才能继续 */
  RUN_PAUSED,           /* 主动暂停，可以继续 */
  RUN_ERROR,            /* 宿主错误，不包括客户机异常 */
} RunReason;

typedef struct {
  RunReason reason;
  MachineStats stats; /* 本次调用的增量 */
} RunResult;

#endif /* RVISS_MACHINE_RUN_H */
