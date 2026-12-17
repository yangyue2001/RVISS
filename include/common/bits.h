/*
 * SPDX-FileCopyrightText: 2026 ECOS Team <ecos-all@ict.ac.cn>
 *
 * SPDX-License-Identifier: MulanPSL-2.0
 */

#ifndef RVISS_COMMON_BITS_H
#define RVISS_COMMON_BITS_H

#include <common/types.h>
#include <stddef.h>

/* BITS(x, 31, 12) extracts bits 31 through 12, inclusive. */
#define BITS(x, hi, lo) (((x) >> (lo)) & ((~0ull) >> (63 - ((hi) - (lo)))))
#define BIT(x, n) (((x) >> (n)) & 1ull)

/* Sign-extend the low len bits of x to 64 bits. */
#define SEXT(x, len)                                                           \
  ({                                                                           \
    sword_t _v = (sword_t)((uint64_t)(x) << (64 - (len)));                     \
    _v >> (64 - (len));                                                        \
  })

/* The caller checks that len does not exceed sizeof(word_t). */
static inline word_t load_le_word(const uint8_t *bytes, size_t len) {
  word_t value = 0;
  for (size_t i = 0; i < len; i++)
    value |= (word_t)bytes[i] << (8 * i);
  return value;
}

static inline void store_le_word(uint8_t *bytes, size_t len, word_t value) {
  for (size_t i = 0; i < len; i++)
    bytes[i] = (uint8_t)(value >> (8 * i));
}

#endif /* RVISS_COMMON_BITS_H */
