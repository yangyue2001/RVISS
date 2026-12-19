/*
 * SPDX-FileCopyrightText: 2026 ECOS Team <ecos-all@ict.ac.cn>
 *
 * SPDX-License-Identifier: MulanPSL-2.0
 */

#include <common.h> /* rviss_panic */

#include <stdarg.h>
#include <stdio.h>
#include <stdlib.h>

/* Fatal internal errors (declared in common/assert.h). */

void rviss_panic(const char *fmt, ...) {
  fflush(stdout);
  fprintf(stderr, "\033[1;31m[panic] ");
  va_list ap;
  va_start(ap, fmt);
  vfprintf(stderr, fmt, ap);
  va_end(ap);
  fprintf(stderr, "\033[0m\n");
  abort();
}
