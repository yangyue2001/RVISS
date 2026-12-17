/*
 * SPDX-FileCopyrightText: 2026 ECOS Team <ecos-all@ict.ac.cn>
 *
 * SPDX-License-Identifier: MulanPSL-2.0
 */

#ifndef RVISS_COMMON_BITS_H
#define RVISS_COMMON_BITS_H

#include <common/types.h>
#include <stddef.h>

/* 位域提取：BITS(x, 31, 12) 取 x[31:12]（含两端） */
#define BITS(x, hi, lo) (((x) >> (lo)) & ((~0ull) >> (63 - ((hi) - (lo)))))
#define BIT(x, n) (((x) >> (n)) & 1ull)

/* 符号扩展：把 x 的低 len 位当有符号数扩展满 64 位 */
#define SEXT(x, len)                                                           \
  ({                                                                           \
    sword_t _v = (sword_t)((uint64_t)(x) << (64 - (len)));                     \
    _v >> (64 - (len));                                                        \
  })

/* len 由调用方检查，最多 sizeof(word_t) 字节。 */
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
