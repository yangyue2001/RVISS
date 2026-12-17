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

static volatile sig_atomic_t pause_requested;

void host_set_pause_request(bool requested) { pause_requested = requested; }

static RunReason run_ticks(uint64_t budget) {
  for (uint64_t i = 0; i < budget; i++) {
    if (pause_requested) {
      pause_requested = 0;
      return machine_halted() ? RUN_HALTED : RUN_PAUSED;
    }
    if (!machine_advance_time())
      return RUN_HALTED;
#ifdef CONFIG_HAS_UART16550
    if (rt_cfg.uart_stdin && !host_console_poll())
      return RUN_ERROR;
#endif
    machine_step_hart();
  }
  /* The final memory access may request shutdown. Let the instruction retire.
   */
  return machine_halted() ? RUN_HALTED : RUN_BUDGET_EXHAUSTED;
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
