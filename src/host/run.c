/*
 * SPDX-FileCopyrightText: 2026 ECOS Team <ecos-all@ict.ac.cn>
 *
 * SPDX-License-Identifier: MulanPSL-2.0
 */

#include <host/host.h>
#include <inttypes.h>
#include <util/config.h>
#include <monitor/monitor.h>
#include <util/log.h>

#include "../machine/machine.h"

/* A budget counts machine ticks, including WFI waits, not retired instructions.
 * Exhaustion returns to the caller; the monitor owns the session lifetime. */
bool host_run_steps(uint64_t budget) {
  for (uint64_t i = 0; i < budget; i++) {
    machine_tick_devices();
#ifdef CONFIG_HAS_UART16550
    if (rt_cfg.uart_stdin && !host_console_poll()) {
      Log("steps = %" PRIu64, i);
      return false;
    }
#endif
    machine_step_hart();
  }
  Log("steps = %" PRIu64, budget);
  return true;
}
