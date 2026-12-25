/*
 * SPDX-FileCopyrightText: 2026 ECOS Team <ecos-all@ict.ac.cn>
 *
 * SPDX-License-Identifier: MulanPSL-2.0
 */

#include "ram_internal.h"
#include <common.h>
#include <common/log.h>
#include <memory/region.h>
#include <stdio.h>

/*
 * Physical regions for RAM and devices.
 */

#define MAX_MEM_REGIONS 16

static MemRegion regions[MAX_MEM_REGIONS];
static int nr_regions;

static bool ranges_overlap(paddr_t a, size_t a_size, paddr_t b, size_t b_size) {
  return a_size > 0 && b_size > 0 && paddr_bits(a) < paddr_bits(b) + b_size &&
         paddr_bits(b) < paddr_bits(a) + a_size;
}

bool mem_region_add(paddr_t base, size_t size, PmaType pma,
                    const MemObject *object) {
  Assert(object != NULL && object->name != NULL,
         "mem_region_add: missing object or name");
  if (!size || size > UINT64_MAX - paddr_bits(base) ||
      nr_regions >= MAX_MEM_REGIONS)
    return false;
  for (int i = 0; i < nr_regions; i++) {
    if (ranges_overlap(base, size, regions[i].base, regions[i].size)) {
      fprintf(stderr, "address ranges for %s and %s overlap\n", object->name,
              regions[i].object.name);
      return false;
    }
  }
  MemRegion *region = &regions[nr_regions++];
  *region = (MemRegion){
      .base = base,
      .size = size,
      .pma = pma,
      .object = *object,
  };
  ram_init_views(region);

  LogDevice("region %-9s [" FMT_PADDR ", " FMT_PADDR "]", object->name,
            paddr_bits(base), paddr_bits(base) + size - 1);
  return true;
}

const MemRegion *mem_region_find(paddr_t addr, size_t len) {
  if (len == 0 || paddr_bits(addr) > UINT64_MAX - (len - 1))
    return NULL;
  for (int i = 0; i < nr_regions; i++) {
    const MemRegion *region = &regions[i];
    const uint64_t bits = paddr_bits(addr);
    const uint64_t base = paddr_bits(region->base);
    if (bits >= base && bits - base < region->size &&
        len <= region->size - (size_t)(bits - base)) {
      return region;
    }
  }
  return NULL;
}

void mem_region_wrap(PmaType pma,
                     void (*wrap)(paddr_t base, MemObject *object)) {
  for (int i = 0; i < nr_regions; ++i) {
    MemRegion *region = &regions[i];
    if (region->pma != pma)
      continue;
    const MemObject prev = region->object;
    wrap(region->base, &region->object);
    if (region->object.read != prev.read || region->object.ctx != prev.ctx)
      region->direct_read = NULL;
    if (region->object.write != prev.write || region->object.ctx != prev.ctx)
      region->direct_write = NULL;
  }
}

void mem_region_reset(void) { nr_regions = 0; }
