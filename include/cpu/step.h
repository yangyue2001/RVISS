/*
 * SPDX-FileCopyrightText: 2026 ECOS Team <ecos-all@ict.ac.cn>
 *
 * SPDX-License-Identifier: MulanPSL-2.0
 */

#ifndef RVISS_CPU_STEP_H
#define RVISS_CPU_STEP_H

#include <cpu/cpu.h>

/* A later interrupt does not replace the retirement or exception result. */
typedef enum {
  STEP_WAITING,        /* Waiting in WFI; no instruction executed */
  STEP_INTERRUPT_ONLY, /* Took an interrupt on wakeup from WFI */
  STEP_RETIRED,
  STEP_EXCEPTION,
} StepResult;

/* Check interrupts after an instruction attempt, or first on WFI wakeup. */
StepResult riscv_step(CpuState *hart);

#endif /* RVISS_CPU_STEP_H */
