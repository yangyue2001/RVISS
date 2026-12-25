/*
 * SPDX-FileCopyrightText: 2026 ECOS Team <ecos-all@ict.ac.cn>
 *
 * SPDX-License-Identifier: MulanPSL-2.0
 */

#include <common/log.h>
#include <cpu/cpu.h>
#include <host/config.h>
#include <host/monitor.h>
#include <host/run.h>
#include <inttypes.h>
#include <machine/machine.h>

RunReason monitor_run(void) {
  return rt_cfg.batch ? monitor_execute(rt_cfg.steps) : ui_mainloop();
}

RunReason monitor_execute(uint64_t budget) {
  const RunResult run = host_run_steps(budget);
#ifdef CONFIG_DEBUG
  static const char *const reason[] = {
      [RUN_BUDGET_EXHAUSTED] = "BUDGET_EXHAUSTED",
      [RUN_HALTED] = "HALTED",
      [RUN_PAUSED] = "PAUSED",
      [RUN_MISMATCH] = "MISMATCH",
      [RUN_ERROR] = "ERROR",
  };
  const CpuArchState *arch = &machine_hart(0)->arch;
  if (!rt_cfg.batch)
    Log("run: ticks = %" PRIu64 ", retired = %" PRIu64, run.stats.ticks,
        run.stats.retired);
  const MachineStats total = machine_stats();
  Log("total: ticks = %" PRIu64 ", retired = %" PRIu64, total.ticks,
      total.retired);
  Log("cpu pc = " FMT_VADDR " priv = %s satp = " FMT_WORD, vaddr_bits(arch->pc),
      cpu_priv_name(arch->priv), arch->csr.satp);
  Log("stop reason: %s, pc = " FMT_VADDR, reason[run.reason],
      vaddr_bits(arch->pc));
#endif
  return run.reason;
}
