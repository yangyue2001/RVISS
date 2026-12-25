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

static inline paddr_t mem_target_paddr(const MemTarget *target) {
  Assert(target != NULL && target->region != NULL,
         "missing prepared memory target");
  return paddr_add(target->region->base, target->offset);
}

static inline const MemObject *mem_target_object(const MemTarget *target) {
  Assert(target != NULL && target->region != NULL,
         "missing prepared memory target");
  return &target->region->object;
}

static inline bool mem_target_writable(const MemTarget *target) {
  return mem_target_object(target)->write != NULL;
}

/* Direct RAM views remain valid until the mapping or its callbacks change.
 * NULL means the caller must go through the corresponding callback. */
static inline const uint8_t *mem_target_read_view(const MemTarget *target) {
  Assert(target != NULL && target->region != NULL,
         "missing prepared memory target");
  const uint8_t *ram = target->region->direct_read;
  return ram ? ram + target->offset : NULL;
}

static inline uint8_t *mem_target_write_view(const MemTarget *target) {
  Assert(target != NULL && target->region != NULL,
         "missing prepared memory target");
  uint8_t *ram = target->region->direct_write;
  return ram ? ram + target->offset : NULL;
}

/* Physical lookup requires an output target. An unmapped span returns false. */
bool paddr_prepare(paddr_t addr, size_t len, MemTarget *target);

/* Require a prepared target and a buffer. A missing or rejecting callback
 * returns false. */
bool mem_target_read(const MemTarget *target, uint8_t *dst);
bool mem_target_peek(const MemTarget *target, uint8_t *dst);
bool mem_target_write(const MemTarget *target, const uint8_t *src);

#endif /* RVISS_MEMORY_PADDR_H */
