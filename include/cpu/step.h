/*
 * SPDX-FileCopyrightText: 2026 ECOS Team <ecos-all@ict.ac.cn>
 *
 * SPDX-License-Identifier: MulanPSL-2.0
 */

#ifndef RVISS_CPU_STEP_H
#define RVISS_CPU_STEP_H

#include <cpu/cpu.h>

/* 同一步可能先退休或发生同步异常，再接收中断。两者分开报告。 */
typedef struct {
  enum {
    STEP_WAITING,        /* WFI 等待，没有执行指令 */
    STEP_INTERRUPT_ONLY, /* WFI 唤醒后直接进入中断 */
    STEP_RETIRED,
    STEP_EXCEPTION,
  } kind;
  word_t interrupt; /* 含最高位的完整原因码，未接收中断时为 0 */
} StepResult;

/* 执行一次指令尝试，然后处理可响应中断。WFI 唤醒时先处理可响应中断。 */
StepResult riscv_step(CpuState* hart);

#endif /* RVISS_CPU_STEP_H */
