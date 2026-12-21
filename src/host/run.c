/*
 * SPDX-FileCopyrightText: 2026 ECOS Team <ecos-all@ict.ac.cn>
 *
 * SPDX-License-Identifier: MulanPSL-2.0
 */

#include <host/config.h>
#include <host/host.h>
#include <host/monitor.h>
#include <signal.h>

#include "../machine/machine.h"

enum { STOP_NONE, STOP_PAUSE, STOP_ERROR };
static volatile sig_atomic_t stop_request;

void host_set_pause_request(bool requested) {
  if (stop_request != STOP_ERROR)
    stop_request = requested ? STOP_PAUSE : STOP_NONE;
}

void host_request_error(void) { stop_request = STOP_ERROR; }

static RunReason run_ticks(uint64_t budget) {
  for (uint64_t i = 0; i < budget; i++) {
    if (stop_request)
      break;
    if (!machine_advance_time())
      return RUN_HALTED;
#ifdef CONFIG_HAS_UART16550
    if (rt_cfg.uart_stdin && !host_console_poll())
      return RUN_ERROR;
#endif
    machine_step_hart();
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
