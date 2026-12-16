/*
 * SPDX-FileCopyrightText: 2026 ECOS Team <ecos-all@ict.ac.cn>
 *
 * SPDX-License-Identifier: MulanPSL-2.0
 */

#include <inttypes.h>
#include <monitor/monitor.h>
#include <util/log.h>

#include "../machine/machine.h"

/* A budget counts machine ticks, including WFI waits, not retired instructions.
 * Exhaustion returns to the caller; the monitor owns the session lifetime. */
bool host_run_steps(uint64_t budget) {
  for (uint64_t i = 0; i < budget; i++) {
    if (!machine_step()) {
      Log("steps = %" PRIu64, i);
      return false;
    }
  }
  Log("steps = %" PRIu64, budget);
  return true;
}
