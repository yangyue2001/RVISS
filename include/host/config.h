/*
 * SPDX-FileCopyrightText: 2026 ECOS Team <ecos-all@ict.ac.cn>
 *
 * SPDX-License-Identifier: MulanPSL-2.0
 */

#ifndef RVISS_HOST_CONFIG_H
#define RVISS_HOST_CONFIG_H

#include <common.h>
#include <common/log.h> /* RuntimeConfig 里用到 LogLevel */

/* 运行期配置（命令行）。 */
typedef struct {
  uint64_t steps; /* 批处理逻辑 tick 预算，默认 UINT64_MAX。 */
  const char* board_path;
  bool dump_dts;
  bool uart_stdin; /* explicit stdin ownership, batch only */
  bool batch;      /* 批处理：不进交互调试器 */

  bool log_trace; /* -t：打开指令 trace（还需编译期 CONFIG_TRACE_INST*） */
  const char* log_file;
  LogLevel log_level;

  const char* image; /* 位置参数：镜像路径 */
} RuntimeConfig;

extern RuntimeConfig rt_cfg;

typedef enum { CLI_RUN, CLI_HELP, CLI_ERROR } CliResult;

CliResult config_parse(int argc, char* argv[]);
void config_print(void);

#endif /* RVISS_HOST_CONFIG_H */
