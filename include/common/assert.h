/*
 * SPDX-FileCopyrightText: 2026 ECOS Team <ecos-all@ict.ac.cn>
 *
 * SPDX-License-Identifier: MulanPSL-2.0
 */

#ifndef RVISS_COMMON_ASSERT_H
#define RVISS_COMMON_ASSERT_H

#include <autoconf.h>
#include <stddef.h>

/* Internal failures only. Guest exceptions go to the trap handler. */
#if defined(__GNUC__)
__attribute__((cold, noreturn, format(printf, 5, 6)))
#endif
void rviss_panic(const char *file, int line, const char *func,
                 const char *condition, const char *fmt, ...);

#define panic(...) rviss_panic(__FILE__, __LINE__, __func__, NULL, __VA_ARGS__)

#if defined(CONFIG_ASSERT) && !defined(NDEBUG)
#define RVISS_ASSERT_ENABLED 1
#else
#define RVISS_ASSERT_ENABLED 0
#endif

/* Keep the compiler's type and format checks even when disabled. Neither
 * the condition nor the message may have required side effects. */
#define Assert(cond, ...)                                                      \
  do {                                                                         \
    if (RVISS_ASSERT_ENABLED && !(cond))                                       \
      rviss_panic(__FILE__, __LINE__, __func__, #cond, __VA_ARGS__);           \
  } while (0)

#endif /* RVISS_COMMON_ASSERT_H */
