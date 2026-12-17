/*
 * SPDX-FileCopyrightText: 2026 ECOS Team <ecos-all@ict.ac.cn>
 *
 * SPDX-License-Identifier: MulanPSL-2.0
 */

#ifndef RVISS_HOST_CONFIG_H
#define RVISS_HOST_CONFIG_H

#include <common.h>
#include <common/log.h> /* LogLevel */

/* Command-line options. */
typedef struct {
  uint64_t steps; /* Batch tick budget; defaults to UINT64_MAX */
  const char *board_path;
  bool dump_dts;
  bool uart_stdin; /* explicit stdin ownership, batch only */
  bool batch;      /* Skip the interactive debugger */

  bool log_trace; /* -t requires CONFIG_TRACE_INST* at build time */
  const char *log_file;
  LogLevel log_level;

  const char *image; /* Positional image path */
} RuntimeConfig;

extern RuntimeConfig rt_cfg;

typedef enum { CLI_RUN, CLI_HELP, CLI_ERROR } CliResult;

CliResult config_parse(int argc, char *argv[]);
void config_print(void);

#endif /* RVISS_HOST_CONFIG_H */
