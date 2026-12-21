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
#include <stdio.h>
#include <stdlib.h>

RuntimeConfig rt_cfg;

static bool parse_decimal(const char *arg, uint64_t *out) {
  if (*arg < '0' || *arg > '9')
    return false;
  char *end;
  errno = 0;
  const unsigned long long value = strtoull(arg, &end, 10);
  if (*end || errno == ERANGE)
    return false;
  *out = value;
  return true;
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
  printf("  -t, --trace              Set log level to TRACE (same as -L 4)\n");
  printf("  -h, --help               Show this help\n");
}

CliResult config_parse(int argc, char *argv[]) {
  rt_cfg = (RuntimeConfig){
      .steps = UINT64_MAX,
      .board_path = RVISS_DEFAULT_BOARD,
      .log_level = LOG_INFO,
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
  while ((o = getopt_long(argc, argv, "bl:L:th", table, NULL)) != -1) {
    switch (o) {
    case OPT_STEPS:
      if (!parse_decimal(optarg, &rt_cfg.steps)) {
        fprintf(stderr, "--steps requires a non-negative decimal step count\n");
        return CLI_ERROR;
      }
      rt_cfg.batch = true;
      break;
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
    case 'L': {
      uint64_t level;
      if (!parse_decimal(optarg, &level) || level >= LOG_LEVEL_NR) {
        fprintf(stderr, "--log-level requires a number from 0 to %d\n",
                LOG_LEVEL_NR - 1);
        return CLI_ERROR;
      }
      rt_cfg.log_level = (LogLevel)level;
      break;
    }
    case 't':
      rt_cfg.log_level = LOG_TRACE;
      break;
    case 'h':
      usage(argv[0]);
      return CLI_HELP;
    default:
      usage(argv[0]);
      return CLI_ERROR;
    }
  }
  if (argc - optind > 1) {
    fprintf(stderr, "only one image may be specified\n");
    return CLI_ERROR;
  }
  if (optind < argc)
    rt_cfg.image = argv[optind];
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
