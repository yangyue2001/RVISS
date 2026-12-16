/*
 * SPDX-FileCopyrightText: 2026 ECOS Team <ecos-all@ict.ac.cn>
 *
 * SPDX-License-Identifier: MulanPSL-2.0
 */

#include <cpu/cpu.h>
#include <inttypes.h>
#include <host/host.h>
#include <host/image.h>
#include <host/monitor.h>
#include <host/config.h>
#include <common/log.h>

#include "../machine/machine.h"

static bool monitor_init(void) {
  MachineConfig cfg;
  if (!host_load_board(rt_cfg.board_path, &cfg)) return false;
  if (!machine_init(&cfg)) return false;
  if (rt_cfg.dump_dts) return true;
#ifdef CONFIG_HAS_UART16550
  host_console_init();
#endif
  if (!rt_cfg.image) return true;

  const paddr_t end = image_load(rt_cfg.image, cfg.ram_base);
  if (!paddr_bits(end)) return false;
  Log("image loaded, end = " FMT_PADDR, paddr_bits(end));
  return true;
}

RunReason monitor_execute(uint64_t budget) {
  const RunResult run = host_run_steps(budget);
#ifdef CONFIG_DEBUG
  static const char* const reason[] = {
      [RUN_BUDGET_EXHAUSTED] = "BUDGET_EXHAUSTED",
      [RUN_HALTED] = "HALTED",
      [RUN_PAUSED] = "PAUSED",
      [RUN_ERROR] = "ERROR",
  };
  const CpuState* hart = machine_hart(0);
  if (!rt_cfg.batch)
    Log("run: ticks = %" PRIu64 ", steps = %" PRIu64 ", retired = %" PRIu64,
        run.stats.ticks, run.stats.steps, run.stats.retired);
  const MachineStats total = machine_stats();
  Log("total: ticks = %" PRIu64 ", steps = %" PRIu64 ", retired = %" PRIu64,
      total.ticks, total.steps, total.retired);
  Log("cpu pc = " FMT_VADDR " priv = %s satp = " FMT_WORD, vaddr_bits(hart->pc),
      cpu_priv_name(hart->priv), hart->csr.satp);
  Log("stop reason: %s, pc = " FMT_VADDR, reason[run.reason],
      vaddr_bits(hart->pc));
#endif
  return run.reason;
}

static bool run_session(void) {
  if (!monitor_init()) return false;
  if (rt_cfg.dump_dts) return host_dump_dts();
  if (rt_cfg.batch) return monitor_execute(rt_cfg.steps) != RUN_ERROR;
  return ui_mainloop();
}

int monitor_run(int argc, char* argv[]) {
  config_parse(argc, argv);
  FILE* log = rt_cfg.log_file ? fopen(rt_cfg.log_file, "w")
                              : (rt_cfg.dump_dts ? stderr : stdout);
  if (!log) {
    perror(rt_cfg.log_file);
    return 2;
  }
  log_set_output(log, rt_cfg.log_level);
  config_print();
  bool ok = run_session();
  log_set_output(NULL, LOG_ERROR);
  if (rt_cfg.log_file && fclose(log) != 0) {
    perror(rt_cfg.log_file);
    return 2;
  }
  return ok ? 0 : 2;
}
