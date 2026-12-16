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

#endif /* RVISS_MACHINE_RUN_H */
