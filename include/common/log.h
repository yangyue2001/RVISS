/*
 * SPDX-FileCopyrightText: 2026 ECOS Team <ecos-all@ict.ac.cn>
 *
 * SPDX-License-Identifier: MulanPSL-2.0
 */

#ifndef RVISS_COMMON_LOG_H
#define RVISS_COMMON_LOG_H

#include <autoconf.h>
#include <stdio.h>

/*
 * Log messages carry both a category and a severity level.
 * Runtime filters can narrow the set of compiled-in traces
 * without rebuilding the simulator.
 */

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
  LOG_CAT_INSTR,       /* Instruction PC, bytes and disassembly */
  LOG_CAT_MEM,         /* Memory accesses */
  LOG_CAT_TRANSLATE,   /* Address translation and TLB */
  LOG_CAT_TRAP,        /* Exceptions and interrupts */
  LOG_CAT_DEVICE,      /* Device accesses */
  LOG_CAT_NR
} LogCategory;

/* NULL disables output. The caller owns the stream. */
void log_set_output(FILE *stream, LogLevel level);
void log_printf(LogCategory cat, LogLevel level, const char *fmt, ...)
    __attribute__((format(printf, 3, 4)));

/*
 * Kconfig controls which messages are compiled in:
 * CONFIG_DEBUG enables regular logging.
 * CONFIG_TRACE_* enables tracing by category.
 * Use --log-level or -t to filter the result at runtime.
 */

/*
 * Regular logs go through RVISS_DEBUG_LOG, gated by CONFIG_DEBUG.
 * Traces use RVISS_LOG directly so each CONFIG_TRACE_* flag controls
 * its own category. Disabled macros do not evaluate their arguments.
 */
#define RVISS_LOG(cat, level, ...) log_printf((cat), (level), __VA_ARGS__)

#ifdef CONFIG_DEBUG
#define RVISS_DEBUG_LOG(...) RVISS_LOG(__VA_ARGS__)
#else
#define RVISS_DEBUG_LOG(...) ((void)0)
#endif

#define Log(...) RVISS_DEBUG_LOG(LOG_CAT_GENERAL, LOG_INFO, __VA_ARGS__)
#define Logw(...) RVISS_DEBUG_LOG(LOG_CAT_GENERAL, LOG_WARN, __VA_ARGS__)
#define Loge(...) RVISS_DEBUG_LOG(LOG_CAT_GENERAL, LOG_ERROR, __VA_ARGS__)
#define LogTrap(...) RVISS_DEBUG_LOG(LOG_CAT_TRAP, LOG_DEBUG, __VA_ARGS__)
#define LogDevice(...) RVISS_DEBUG_LOG(LOG_CAT_DEVICE, LOG_DEBUG, __VA_ARGS__)

#if defined(CONFIG_TRACE_INST) || defined(CONFIG_TRACE_INST_DASM)
#define LogInstr(...) RVISS_LOG(LOG_CAT_INSTR, LOG_TRACE, __VA_ARGS__)
#else
#define LogInstr(...) ((void)0)
#endif

#ifdef CONFIG_TRACE_MEM
#define LogMem(...) RVISS_LOG(LOG_CAT_MEM, LOG_TRACE, __VA_ARGS__)
#else
#define LogMem(...) ((void)0)
#endif

#ifdef CONFIG_TRACE_MMU
#define LogTlb(...) RVISS_LOG(LOG_CAT_TRANSLATE, LOG_TRACE, __VA_ARGS__)
#else
#define LogTlb(...) ((void)0)
#endif

#endif /* RVISS_COMMON_LOG_H */
