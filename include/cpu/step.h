/*
 * SPDX-FileCopyrightText: 2026 ECOS Team <ecos-all@ict.ac.cn>
 *
 * SPDX-License-Identifier: MulanPSL-2.0
 */

#ifndef RVISS_CPU_STEP_H
#define RVISS_CPU_STEP_H

#include <cpu/cpu.h>

/* 执行一次指令尝试，然后处理可响应中断。WFI 唤醒时先处理可响应中断。 */
void riscv_step(CpuState* hart);

#endif /* RVISS_CPU_STEP_H */
