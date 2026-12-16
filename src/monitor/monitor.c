/*
 * SPDX-FileCopyrightText: 2026 ECOS Team <ecos-all@ict.ac.cn>
 *
 * SPDX-License-Identifier: MulanPSL-2.0
 */

#include <cpu/cpu.h>
#include <host/host.h>
#include <memory/image.h>
#include <monitor/monitor.h>
#include <util/config.h>
#include <util/log.h>

#include "../machine/machine.h"

static bool monitor_init(void) {
  MachineConfig cfg;
  if (!machine_load_board(rt_cfg.board_path, &cfg)) return false;
  if (!machine_init(&cfg)) return false;
#ifdef CONFIG_HAS_UART16550
  host_console_init();
#endif
  if (!rt_cfg.image) return true;

  const paddr_t end = image_load(rt_cfg.image, cfg.ram_base);
  if (!paddr_bits(end)) return false;
  Log("image loaded, end = " FMT_PADDR, paddr_bits(end));
  return true;
}

int monitor_run(int argc, char* argv[]) {
  config_parse(argc, argv);
  log_init(rt_cfg.log_file);
  log_set_level(rt_cfg.log_level);
  config_print();
  if (!monitor_init()) {
    log_close();
    return 2;
  }

  bool ok = rt_cfg.batch ? host_run_steps(rt_cfg.steps) : ui_mainloop();
#ifdef CONFIG_DEBUG
  const CpuState* hart = machine_cpu();
  Log("cpu pc = " FMT_VADDR " priv = %s satp = " FMT_WORD, vaddr_bits(hart->pc),
      cpu_priv_name(hart->priv), hart->csr.satp);
  Log("stop reason: %s, pc = " FMT_VADDR, ok ? "STOPPED" : "ABORTED",
      vaddr_bits(hart->pc));
#endif
  log_close();
  return ok ? 0 : 2;
}
