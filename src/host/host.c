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
#include <machine/machine.h>
#include <stdio.h>
#include <stdlib.h>

#include "internal.h"
#ifdef RVISS_DIFFTEST
#include "difftest/difftest.h"
#endif

static FILE *log_file;

HostResult host_init(void) {
  if (rt_cfg.log_file) {
    log_file = host_open_log(rt_cfg.log_file, rt_cfg.board_path, rt_cfg.image);
    if (!log_file)
      return HOST_ERROR;
  }
  FILE *output = rt_cfg.dump_dts ? stderr : stdout;
  log_set_output(log_file ? log_file : output, rt_cfg.log_level);
  Log("config: batch=%d log-level=%d", rt_cfg.batch, rt_cfg.log_level);

  MachineConfig cfg;
  if (!host_load_board(rt_cfg.board_path, &cfg))
    return HOST_ERROR;
  if (!machine_init(&cfg))
    return HOST_ERROR;
  if (rt_cfg.dump_dts)
    return HOST_OK;
  if (rt_cfg.uart_stdin && !machine_console_uart()) {
    fprintf(stderr, "--uart-stdin requires a console UART on this board\n");
    return HOST_ERROR;
  }
#ifdef CONFIG_HAS_UART16550
  host_console_init();
#endif
  if (!rt_cfg.image)
    return HOST_OK;

  ImageLayout *layout = NULL;
#ifdef RVISS_DIFFTEST
  ImageLayout image;
  if (rt_cfg.diff)
    layout = &image;
#endif
  if (!image_load(rt_cfg.image, layout))
    return HOST_ERROR;
#ifdef RVISS_DIFFTEST
  if (rt_cfg.diff) {
    const HostResult result = difftest_init(rt_cfg.diff, &image);
    free(image.ranges);
    return result;
  }
#endif
  return HOST_OK;
}

HostResult host_run(void) {
  if (rt_cfg.dump_dts)
    return host_dump_dts() ? HOST_OK : HOST_ERROR;

  const RunReason reason = monitor_run();
  if (reason == RUN_ERROR)
    return HOST_ERROR;
  if (reason == RUN_MISMATCH)
    return HOST_MISMATCH;
#ifdef RVISS_DIFFTEST
  if (rt_cfg.diff)
    difftest_report();
#endif
  return HOST_OK;
}

bool host_shutdown(void) {
#ifdef RVISS_DIFFTEST
  difftest_shutdown();
#endif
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
