/*
 * SPDX-FileCopyrightText: 2026 ECOS Team <ecos-all@ict.ac.cn>
 *
 * SPDX-License-Identifier: MulanPSL-2.0
 */

#include <memory/paddr.h>

#include "../internal.h"

bool host_mem_peek(paddr_t addr, int len, word_t *value) {
  Assert(value != NULL, "host_mem_peek: missing value output");
  if (len != 1 && len != 2 && len != 4 && len != 8)
    return false;
  MemTarget target;
  uint8_t bytes[sizeof(word_t)];
  if (!paddr_prepare(addr, (size_t)len, &target) ||
      !mem_target_peek(&target, bytes))
    return false;
  *value = load_le_word(bytes, (size_t)len);
  return true;
}
