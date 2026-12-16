/*
 * SPDX-FileCopyrightText: 2026 ECOS Team <ecos-all@ict.ac.cn>
 *
 * SPDX-License-Identifier: MulanPSL-2.0
 */

#ifndef RVISS_CPU_STEP_H
#define RVISS_CPU_STEP_H

#include <cpu/cpu.h>
#include <cpu/interrupt.h>

typedef enum {
  STEP_WAITING,        /* WFI 等待，没有执行指令 */
  STEP_INTERRUPT_ONLY, /* WFI 唤醒后直接进入中断 */
  STEP_RETIRED,
  STEP_EXCEPTION,
} StepKind;

/* kind 描述指令执行结果。退休或同步异常后，同一步仍可能接收中断。 */
typedef struct {
  StepKind kind;
  Exception cause; /* cause 和 tval 仅在 STEP_EXCEPTION 时有效，原因码可为 0 */
  word_t tval;
  vaddr_t pc;       /* 步开始时的 PC */
  vaddr_t next_pc;  /* 步结束时的 PC，包括陷阱跳转 */
  word_t interrupt; /* 含最高位的完整原因码，未接收中断时为 0 */
  vaddr_t interrupt_epc; /* 仅在接收中断时有效，记录进入中断前的 PC */
} StepResult;

/* 执行一次指令尝试，然后处理可响应中断。WFI 唤醒时先处理可响应中断。 */
StepResult riscv_step(CpuState* hart);

#endif /* RVISS_CPU_STEP_H */
