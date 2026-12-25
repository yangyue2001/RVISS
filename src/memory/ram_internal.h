/*
 * SPDX-FileCopyrightText: 2026 ECOS Team <ecos-all@ict.ac.cn>
 *
 * SPDX-License-Identifier: MulanPSL-2.0
 */

#ifndef RVISS_MEMORY_RAM_INTERNAL_H
#define RVISS_MEMORY_RAM_INTERNAL_H

#include <memory/region.h>
#include <string.h>

uint8_t *ram_direct_data(const MemObject *object, size_t size);

/* Constant sizes let the compiler inline common, possibly unaligned copies. */
static inline void ram_copy(uint8_t *dst, const uint8_t *src, size_t len) {
  switch (len) {
  case 1:
    memcpy(dst, src, 1);
    break;
  case 2:
    memcpy(dst, src, 2);
    break;
  case 4:
    memcpy(dst, src, 4);
    break;
  case 8:
    memcpy(dst, src, 8);
    break;
  default:
    memcpy(dst, src, len);
  }
}

#endif /* RVISS_MEMORY_RAM_INTERNAL_H */
