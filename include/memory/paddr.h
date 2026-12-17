/*
 * SPDX-FileCopyrightText: 2026 ECOS Team <ecos-all@ict.ac.cn>
 *
 * SPDX-License-Identifier: MulanPSL-2.0
 */

#ifndef RVISS_MEMORY_PADDR_H
#define RVISS_MEMORY_PADDR_H

#include <common.h>
#include <memory/region.h>

/* A resolved region-relative span, held only for the current instruction. */
typedef struct {
  const MemRegion *region;
  size_t offset;
  size_t len;
} MemTarget;

static inline bool mem_target_writable(const MemTarget *target) {
  return target->region->object.write != NULL;
}

/* Physical address lookup and RAM/MMIO callbacks; no RISC-V policy here. */
bool paddr_prepare(paddr_t addr, size_t len, MemTarget *target);
bool mem_target_read(const MemTarget *target, uint8_t *dst);
bool mem_target_peek(const MemTarget *target, uint8_t *dst);
bool mem_target_write(const MemTarget *target, const uint8_t *src);

#endif /* RVISS_MEMORY_PADDR_H */
