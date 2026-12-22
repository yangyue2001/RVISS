/*
 * SPDX-FileCopyrightText: 2026 ECOS Team <ecos-all@ict.ac.cn>
 *
 * SPDX-License-Identifier: MulanPSL-2.0
 */

#include <host/config.h>
#include <host/host.h>
#include <host/run.h>
#include <machine/machine.h>
#include <signal.h>

#include "internal.h"
#ifdef RVISS_DIFFTEST
#include "difftest/difftest.h"
#endif

enum { STOP_NONE, STOP_PAUSE, STOP_ERROR };
static volatile sig_atomic_t stop_request;

void host_set_pause_request(bool requested) {
  if (stop_request != STOP_ERROR)
    stop_request = requested ? STOP_PAUSE : STOP_NONE;
}

void host_request_error(void) { stop_request = STOP_ERROR; }

static inline HostResult check_event(StepEvent event) {
#ifdef RVISS_DIFFTEST
  if (rt_cfg.diff)
    return difftest_check(event);
#else
  (void)event;
#endif
  return HOST_OK;
}

static RunReason run_ticks(uint64_t budget) {
  for (uint64_t i = 0; i < budget; i++) {
    if (stop_request)
      break;
#ifdef RVISS_DIFFTEST
    if (rt_cfg.diff && !difftest_can_step())
      return RUN_ERROR;
#endif
    if (!machine_advance_time())
      return RUN_HALTED;
#ifdef CONFIG_HAS_UART16550
    if (rt_cfg.uart_stdin && !host_console_poll())
      return RUN_ERROR;
#endif
    const StepResult step = machine_step_hart();
    HostResult result = check_event(step.event);
    if (result == HOST_OK && step.recheck_irq && machine_take_interrupt())
      result = check_event(STEP_INTERRUPT);
    if (result != HOST_OK)
      return result == HOST_MISMATCH ? RUN_MISMATCH : RUN_ERROR;
  }
  /* Even the last instruction can fail to transmit or request shutdown. */
  const sig_atomic_t request = stop_request;
  stop_request = STOP_NONE;
  if (request == STOP_ERROR)
    return RUN_ERROR;
  if (machine_halted())
    return RUN_HALTED;
  return request == STOP_PAUSE ? RUN_PAUSED : RUN_BUDGET_EXHAUSTED;
}

RunResult host_run_steps(uint64_t budget) {
  const MachineStats start = machine_stats();
  const RunReason reason = run_ticks(budget);
  const MachineStats end = machine_stats();
  return (RunResult){
      .reason = reason,
      .stats = {.ticks = end.ticks - start.ticks,
                .retired = end.retired - start.retired},
  };
}
