/*
 * SPDX-FileCopyrightText: 2026 ECOS Team <ecos-all@ict.ac.cn>
 *
 * SPDX-License-Identifier: MulanPSL-2.0
 */

#include <common/assert.h>

#include <stdarg.h>
#include <stdbool.h>
#include <stdio.h>
#include <stdlib.h>
#include <unistd.h>

void rviss_panic(const char *file, int line, const char *func,
                 const char *condition, const char *fmt, ...) {
  fflush(stdout);
  const char *no_color = getenv("NO_COLOR");
  const bool color = isatty(STDERR_FILENO) && !(no_color && *no_color);
  fprintf(stderr, "%s[%s]%s %s:%d: %s: ", color ? "\033[1;31m" : "",
          condition ? "assert" : "panic", color ? "\033[0m" : "", file, line,
          func);
  if (condition)
    fprintf(stderr, "(%s) failed: ", condition);
  va_list ap;
  va_start(ap, fmt);
  vfprintf(stderr, fmt, ap);
  va_end(ap);
  fputc('\n', stderr);
  abort();
}
