/*
 * SPDX-FileCopyrightText: 2026 ECOS Team <ecos-all@ict.ac.cn>
 *
 * SPDX-License-Identifier: MulanPSL-2.0
 */

#include <common.h>
#include <memory/paddr.h>
#include <memory/region.h>

bool paddr_prepare(paddr_t addr, size_t len, MemTarget *target) {
  Assert(target != NULL, "paddr_prepare: missing target output");
  const MemRegion *region = mem_region_find(addr, len);
  if (region == NULL)
    return false;
  /* mem_region_find checked the entire span against the size_t region size. */
  const uint64_t delta = paddr_distance(addr, region->base);
  *target = (MemTarget){.region = region, .offset = (size_t)delta, .len = len};
  return true;
}

bool mem_target_read(const MemTarget *target, uint8_t *dst) {
  Assert(dst != NULL, "mem_target_read: missing destination buffer");
  const MemObject *obj = mem_target_object(target);
  return obj->read && obj->read(obj->ctx, target->offset, target->len, dst);
}

bool mem_target_peek(const MemTarget *target, uint8_t *dst) {
  Assert(dst != NULL, "mem_target_peek: missing destination buffer");
  const MemObject *obj = mem_target_object(target);
  return obj->peek && obj->peek(obj->ctx, target->offset, target->len, dst);
}

bool mem_target_write(const MemTarget *target, const uint8_t *src) {
  Assert(src != NULL, "mem_target_write: missing source buffer");
  const MemObject *obj = mem_target_object(target);
  return obj->write && obj->write(obj->ctx, target->offset, target->len, src);
}
