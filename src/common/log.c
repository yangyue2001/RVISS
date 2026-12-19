/*
 * SPDX-FileCopyrightText: 2026 ECOS Team <ecos-all@ict.ac.cn>
 *
 * SPDX-License-Identifier: MulanPSL-2.0
 */

#include <common.h>
#include <common/log.h>
#include <stdarg.h>
#include <stdio.h>

static FILE *log_fp;
static LogLevel min_level = LOG_INFO;

static const char *level_name[LOG_LEVEL_NR] = {
    "ERROR", "WARN", "INFO", "DEBUG", "TRACE",
};

static const char *category_name[LOG_CAT_NR] = {
    "general",
    "trap",
    "dev",
};

void log_set_output(FILE *stream, LogLevel level) {
  log_fp = stream;
  min_level = level;
}

void log_printf(LogCategory cat, LogLevel level, const char *fmt, ...) {
  if (log_fp == NULL || level > min_level) {
    return;
  }

  fprintf(log_fp, "[%-5s %-7s] ", level_name[level], category_name[cat]);

  va_list ap;
  va_start(ap, fmt);
  vfprintf(log_fp, fmt, ap);
  va_end(ap);

  fputc('\n', log_fp);
  fflush(log_fp);
}
