/*
 * SPDX-FileCopyrightText: 2026 ECOS Team <ecos-all@ict.ac.cn>
 *
 * SPDX-License-Identifier: MulanPSL-2.0
 */

#include <common/log.h>
#include <host/config.h>
#include <host/host.h>
#include <host/image.h>
#include <host/monitor.h>
#include <stdio.h>

#include "../machine/machine.h"

static FILE *log_file;

bool host_init(void) {
  if (rt_cfg.log_file) {
    log_file = fopen(rt_cfg.log_file, "w");
    if (!log_file) {
      perror(rt_cfg.log_file);
      return false;
    }
  }
  FILE *output = rt_cfg.dump_dts ? stderr : stdout;
  log_set_output(log_file ? log_file : output, rt_cfg.log_level);
  Log("config: batch=%d log-level=%d", rt_cfg.batch, rt_cfg.log_level);

  MachineConfig cfg;
  if (!host_load_board(rt_cfg.board_path, &cfg))
    return false;
  if (!machine_init(&cfg))
    return false;
  if (rt_cfg.dump_dts)
    return true;
  if (rt_cfg.uart_stdin && !machine_console_uart()) {
    fprintf(stderr, "--uart-stdin requires a console UART on this board\n");
    return false;
  }
#ifdef CONFIG_HAS_UART16550
  host_console_init();
#endif
  if (!rt_cfg.image)
    return true;

  const paddr_t end = image_load(rt_cfg.image, cfg.ram_base);
  if (!paddr_bits(end))
    return false;
  Log("image loaded, end = " FMT_PADDR, paddr_bits(end));
  return true;
}

bool host_run(void) {
  if (rt_cfg.dump_dts)
    return host_dump_dts();
  if (rt_cfg.batch)
    return monitor_execute(rt_cfg.steps) != RUN_ERROR;
  return ui_mainloop();
}

bool host_shutdown(void) {
  machine_shutdown();
  log_set_output(NULL, LOG_ERROR);
  if (!log_file)
    return true;

  const bool failed = ferror(log_file);
  const int status = fclose(log_file);
  log_file = NULL;
  if (status != 0)
    perror(rt_cfg.log_file);
  else if (failed)
    fprintf(stderr, "cannot write log file %s\n", rt_cfg.log_file);
  return status == 0 && !failed;
}
