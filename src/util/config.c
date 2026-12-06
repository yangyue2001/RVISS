#include <common.h>
#include <getopt.h>
#include <util/config.h>
#include <util/log.h>

/*
 * 命令行解析。
 * 只处理"本次运行的覆盖"，板级默认值在 src/machine/boards 下的板级文件里
 * （由 Kconfig 决定）。
 */

RuntimeConfig rt_cfg;

void config_print(void) {
  Log("config: batch=%d trace=%d mem_override=%s", rt_cfg.batch, rt_cfg.log_trace,
      rt_cfg.ram_size_override ? "yes" : "no");
}

static void usage(const char* prog) {
  printf("用法: %s [选项] [镜像]\n\n", prog);
  printf("  -b, --batch              批处理模式（不进交互调试器）\n");
  printf("      --uart-stdin         将批处理 stdin 接到客户机串口\n");
  printf("  -m, --memory SIZE        RAM 大小覆盖，如 128M / 1G\n");
  printf("  -l, --log FILE           日志输出到文件（默认 stdout）\n");
  printf(
      "  -L, --log-level N        日志等级 0=ERROR..4=TRACE（默认 2=INFO）\n");
  printf("  -t, --trace              打开指令 trace（等级自动设为 TRACE）\n");
  printf("  -h, --help               显示本帮助\n");
}

/* 解析 256M / 1G / 0x... 这类大小 */
static size_t parse_size(const char* s) {
  char* end = NULL;
  unsigned long long v = strtoull(s, &end, 0);
  if (end != NULL && *end != '\0') {
    switch (*end) {
      case 'k':
      case 'K':
        v <<= 10;
        break;
      case 'm':
      case 'M':
        v <<= 20;
        break;
      case 'g':
      case 'G':
        v <<= 30;
        break;
      default:
        panic("无法解析大小 '%s'", s);
    }
  }
  return (size_t)v;
}

void config_parse(int argc, char* argv[]) {
  rt_cfg = (RuntimeConfig){
      .ram_size_override = 0,
      .batch = false,
      .log_trace = false,
      .log_file = NULL,
      .log_level = LOG_INFO,
      .image = NULL,
  };

  enum { OPT_UART_STDIN = 1000 };

  static const struct option table[] = {
      {"uart-stdin", no_argument, NULL, OPT_UART_STDIN},
      {"batch", no_argument, NULL, 'b'},
      {"memory", required_argument, NULL, 'm'},
      {"log", required_argument, NULL, 'l'},
      {"log-level", required_argument, NULL, 'L'},
      {"trace", no_argument, NULL, 't'},
      {"help", no_argument, NULL, 'h'},
      {0, 0, 0, 0},
  };

  int o;
  while ((o = getopt_long(argc, argv, "-bm:l:L:th", table, NULL)) != -1) {
    switch (o) {
      case OPT_UART_STDIN:
        rt_cfg.uart_stdin = true;
        break;
      case 'b':
        rt_cfg.batch = true;
        break;
      case 'm':
        rt_cfg.ram_size_override = parse_size(optarg);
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
        break; /* 位置参数：镜像 */
      case 'h':
        usage(argv[0]);
        exit(0);
      default:
        usage(argv[0]);
        exit(1);
    }
  }
  if (rt_cfg.uart_stdin && !rt_cfg.batch) {
    fprintf(stderr, "--uart-stdin requires --batch\n");
    exit(1);
  }
}
