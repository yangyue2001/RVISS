/*
 * SPDX-FileCopyrightText: 2026 ECOS Team <ecos-all@ict.ac.cn>
 *
 * SPDX-License-Identifier: MulanPSL-2.0
 */

#ifndef RVISS_CPU_STEP_H
#define RVISS_CPU_STEP_H

#include <cpu/cpu.h>

/* One architectural event. Only STEP_RETIRED counts as a retirement. */
typedef enum {
  STEP_WAITING,   /* Waiting in WFI; no instruction executed */
  STEP_INTERRUPT, /* Entered a handler without fetching an instruction */
  STEP_RETIRED,
  STEP_EXCEPTION,
} StepEvent;

typedef struct {
  StepEvent event;
  /* After observing retirement, call riscv_take_interrupt before resampling
   * inputs if this instruction could have changed interrupt eligibility. */
  bool recheck_irq;
} StepResult;

/* Arbitrate before fetch, then execute at most one instruction. */
StepResult riscv_step(CpuState *hart);
/* Never fetch. True means a separate STEP_INTERRUPT event occurred. */
bool riscv_take_interrupt(CpuState *hart);

#endif /* RVISS_CPU_STEP_H */
