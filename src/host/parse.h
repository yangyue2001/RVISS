/*
 * SPDX-FileCopyrightText: 2026 ECOS Team <ecos-all@ict.ac.cn>
 *
 * SPDX-License-Identifier: MulanPSL-2.0
 */

#ifndef RVISS_HOST_PARSE_H
#define RVISS_HOST_PARSE_H

#include <errno.h>
#include <stdbool.h>
#include <stdint.h>
#include <stdlib.h>

/* Reject signs, whitespace, overflow and partially parsed values. */
static inline bool host_parse_uint(const char *arg, int base, uint64_t *out) {
  if (!arg || *arg < '0' || *arg > '9')
    return false;
  char *end;
  errno = 0;
  const unsigned long long value = strtoull(arg, &end, base);
  if (*end || errno == ERANGE)
    return false;
  *out = value;
  return true;
}

#endif /* RVISS_HOST_PARSE_H */
