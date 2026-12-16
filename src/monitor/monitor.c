/*
 * SPDX-FileCopyrightText: 2026 ECOS Team <ecos-all@ict.ac.cn>
 *
 * SPDX-License-Identifier: MulanPSL-2.0
 */

#include <common.h>
#include <cpu/cpu.h>
#include <monitor/monitor.h>
#include <util/config.h>
#include <util/log.h>
#include <util/state.h>

#include "../engine/engine.h"
#include "../machine/machine.h"

/*
 * monitor：参数 → 主机日志 → 板卡 → 引擎。
 * 批处理运行至给定步数或客户机停机；交互模式进入 ui.c。
 * 日志是主机诊断。machine_init 复位 CPU 并登记外设。
 * 仿真器复位和镜像在 engine_init。
 */

void ui_mainloop(void);

static void host_log_init(void) {
  log_init(rt_cfg.log_file);
  log_set_level(rt_cfg.log_level);
  config_print();
}

void monitor_init(int argc, char* argv[]) {
  config_parse(argc, argv);
  host_log_init();

  MachineConfig cfg;
  if (!machine_load_board(rt_cfg.board_path, &cfg)) exit(EXIT_FAILURE);
  machine_init(&cfg);
  engine_init();
}

static void print_summary(void) {
  Log("cpu pc = " FMT_VADDR " priv = %s satp = " FMT_WORD, vaddr_bits(cpu.pc),
      cpu_priv_name(cpu.priv), cpu.csr.satp);
  Log("stop reason: %s, pc = " FMT_VADDR,
      ((const char*[]){"RUNNING", "STOPPED", "ABORTED"})[sim.state],
      vaddr_bits(sim.halt_pc));
}

int monitor_run(void) {
  if (rt_cfg.batch) {
    engine_exec(rt_cfg.steps);
  } else {
    ui_mainloop();
  }

  print_summary();
  log_close();
  return sim_exit_code();
}
