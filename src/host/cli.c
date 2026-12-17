/*
 * SPDX-FileCopyrightText: 2026 ECOS Team <ecos-all@ict.ac.cn>
 *
 * SPDX-License-Identifier: MulanPSL-2.0
 */

#include <common.h>
#include <common/log.h>
#include <errno.h>
#include <getopt.h>
#include <host/config.h>

RuntimeConfig rt_cfg;

void config_print(void) {
  Log("config: batch=%d trace=%d", rt_cfg.batch, rt_cfg.log_trace);
}

static void usage(const char *prog) {
  printf("Usage: %s [options] [image]\n\n", prog);
  printf("  -b, --batch              Run without the interactive debugger\n");
  printf(
      "      --steps N            Run at most N ticks, including WFI waits\n");
  printf(
      "      --board FILE         Load board JSON (default: minimal.json)\n");
  printf("      --dump-dts           Print the board device tree and exit\n");
  printf("      --uart-stdin         Route stdin to the guest UART in batch "
         "mode\n");
  printf("  -l, --log FILE           Write logs to FILE (default: stdout)\n");
  printf("  -L, --log-level N        Set log level 0=ERROR..4=TRACE (default: "
         "2=INFO)\n");
  printf("  -t, --trace              Trace instructions and set log level to "
         "TRACE\n");
  printf("  -h, --help               Show this help\n");
}

CliResult config_parse(int argc, char *argv[]) {
  rt_cfg = (RuntimeConfig){
      .steps = UINT64_MAX,
      .board_path = RVISS_DEFAULT_BOARD,
      .batch = false,
      .log_trace = false,
      .log_file = NULL,
      .log_level = LOG_INFO,
      .image = NULL,
  };

  enum { OPT_UART_STDIN = 1000, OPT_STEPS, OPT_BOARD, OPT_DUMP_DTS };

  static const struct option table[] = {
      {"uart-stdin", no_argument, NULL, OPT_UART_STDIN},
      {"steps", required_argument, NULL, OPT_STEPS},
      {"board", required_argument, NULL, OPT_BOARD},
      {"dump-dts", no_argument, NULL, OPT_DUMP_DTS},
      {"batch", no_argument, NULL, 'b'},
      {"log", required_argument, NULL, 'l'},
      {"log-level", required_argument, NULL, 'L'},
      {"trace", no_argument, NULL, 't'},
      {"help", no_argument, NULL, 'h'},
      {0, 0, 0, 0},
  };

  int o;
  while ((o = getopt_long(argc, argv, "-bl:L:th", table, NULL)) != -1) {
    switch (o) {
    case OPT_STEPS: {
      char *end;
      errno = 0;
      rt_cfg.steps = strtoull(optarg, &end, 10);
      if (*optarg < '0' || *optarg > '9' || *end || errno == ERANGE) {
        fprintf(stderr, "--steps requires a non-negative decimal step count\n");
        return CLI_ERROR;
      }
      rt_cfg.batch = true;
      break;
    }
    case OPT_DUMP_DTS:
      rt_cfg.dump_dts = true;
      break;
    case OPT_BOARD:
      rt_cfg.board_path = optarg;
      break;
    case OPT_UART_STDIN:
      rt_cfg.uart_stdin = true;
      break;
    case 'b':
      rt_cfg.batch = true;
      break;
    case 'l':
      rt_cfg.log_file = optarg;
      break;
    case 'L':
      rt_cfg.log_level = (LogLevel)atoi(optarg);
      break;
    case 't':
      rt_cfg.log_trace = true;
      rt_cfg.log_level = LOG_TRACE;
      break;
    case 1:
      rt_cfg.image = optarg;
      break; /* Positional image argument */
    case 'h':
      usage(argv[0]);
      return CLI_HELP;
    default:
      usage(argv[0]);
      return CLI_ERROR;
    }
  }
  if (rt_cfg.dump_dts && (rt_cfg.image || rt_cfg.batch || rt_cfg.uart_stdin)) {
    fprintf(stderr,
            "--dump-dts cannot be combined with an image or run options\n");
    return CLI_ERROR;
  }
  if (rt_cfg.uart_stdin && !rt_cfg.batch) {
    fprintf(stderr, "--uart-stdin requires --batch\n");
    return CLI_ERROR;
  }
  return CLI_RUN;
}
