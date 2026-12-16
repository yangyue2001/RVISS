/*
 * SPDX-FileCopyrightText: 2026 ECOS Team <ecos-all@ict.ac.cn>
 *
 * SPDX-License-Identifier: MulanPSL-2.0
 */

#ifndef RVISS_ENGINE_ENGINE_H
#define RVISS_ENGINE_ENGINE_H

#include <cpu/step.h>

void engine_init(void); /* 译码表；若已配置镜像则装入 RAM。不复位机器 */
bool engine_step(void);
/* 至多 n 个解释器步。 */
uint64_t engine_exec(uint64_t n);

#endif /* RVISS_ENGINE_ENGINE_H */
