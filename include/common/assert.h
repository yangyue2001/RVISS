/*
 * SPDX-FileCopyrightText: 2026 ECOS Team <ecos-all@ict.ac.cn>
 *
 * SPDX-License-Identifier: MulanPSL-2.0
 */

#ifndef RVISS_COMMON_ASSERT_H
#define RVISS_COMMON_ASSERT_H

#include <autoconf.h>
#include <stdio.h>
#include <stdlib.h>

/*
 * Report an unrecoverable internal error.
 * Guest exceptions such as ECALL and page faults go to the trap handler.
 *
 * The implementation lives in src/common/panic.c. The noreturn attribute
 * lets the compiler recognize that a path ending in panic cannot
 * fall through, even in a function that returns a value.
 */

#if defined(__GNUC__)
__attribute__((noreturn, format(printf, 1, 2)))
#endif
void rviss_panic(const char *fmt, ...);

#define panic(...) rviss_panic(__VA_ARGS__)

/*
 * When enabled, a failed assertion calls panic.
 * When disabled, the condition still runs for its side effects (e.g.,
 * Assert(mem_init())), but the formatting arguments are not evaluated.
 * Use panic() directly for unconditional failures.
 */
#ifdef CONFIG_ASSERT
#define Assert(cond, ...)                                                      \
  do {                                                                         \
    if (!(cond))                                                               \
      rviss_panic(__VA_ARGS__);                                                \
  } while (0)
#else
#define Assert(cond, ...) ((void)(cond))
#endif

#endif /* RVISS_COMMON_ASSERT_H */
