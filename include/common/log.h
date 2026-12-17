/*
 * SPDX-FileCopyrightText: 2026 ECOS Team <ecos-all@ict.ac.cn>
 *
 * SPDX-License-Identifier: MulanPSL-2.0
 */

#ifndef RVISS_COMMON_LOG_H
#define RVISS_COMMON_LOG_H

#include <autoconf.h>
#include <stdio.h>

typedef enum {
  LOG_ERROR = 0,
  LOG_WARN,
  LOG_INFO,
  LOG_DEBUG,
  LOG_TRACE,
  LOG_LEVEL_NR
} LogLevel;

typedef enum {
  LOG_CAT_GENERAL = 0, /* Startup, statistics and monitor */
  LOG_CAT_TRAP,        /* Exceptions and interrupts */
  LOG_CAT_DEVICE,      /* Device accesses */
  LOG_CAT_NR
} LogCategory;

/* NULL disables output. The caller owns the stream. */
void log_set_output(FILE *stream, LogLevel level);
void log_printf(LogCategory cat, LogLevel level, const char *fmt, ...)
    __attribute__((format(printf, 3, 4)));

/* Disabled logs do not evaluate their arguments. */
#ifdef CONFIG_DEBUG
#define RVISS_LOG(...) log_printf(__VA_ARGS__)
#else
#define RVISS_LOG(...) ((void)0)
#endif

#define Log(...) RVISS_LOG(LOG_CAT_GENERAL, LOG_INFO, __VA_ARGS__)
#define Loge(...) RVISS_LOG(LOG_CAT_GENERAL, LOG_ERROR, __VA_ARGS__)
#define LogTrap(...) RVISS_LOG(LOG_CAT_TRAP, LOG_DEBUG, __VA_ARGS__)
#define LogDevice(...) RVISS_LOG(LOG_CAT_DEVICE, LOG_DEBUG, __VA_ARGS__)

#endif /* RVISS_COMMON_LOG_H */
