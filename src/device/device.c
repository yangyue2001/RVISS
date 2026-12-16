/*
 * SPDX-FileCopyrightText: 2026 ECOS Team <ecos-all@ict.ac.cn>
 *
 * SPDX-License-Identifier: MulanPSL-2.0
 */

#include <common.h>
#include <device/device.h>
#include <memory/paddr.h>
#include <common/log.h>

/*
 * 物理区域表。RAM 和外设都登记在这里。
 * 节拍不在这里：板卡按登记顺序调用 MemObject 的 advance 和 update。
 */

#define MAX_MEM_REGIONS 16

static MemRegion regions[MAX_MEM_REGIONS];
static int nr_regions;

static bool ranges_overlap(paddr_t a, size_t a_size, paddr_t b, size_t b_size) {
  return a_size > 0 && b_size > 0 && paddr_bits(a) < paddr_bits(b) + b_size &&
         paddr_bits(b) < paddr_bits(a) + a_size;
}

bool mem_region_add(paddr_t base, size_t size, const MemObject* object) {
  Assert(object != NULL && object->name != NULL,
         "mem_region_add: 设备或名字为空");
  if (!size || size > UINT64_MAX - paddr_bits(base) ||
      nr_regions >= MAX_MEM_REGIONS)
    return false;
  for (int i = 0; i < nr_regions; i++) {
    if (ranges_overlap(base, size, regions[i].base, regions[i].size)) {
      fprintf(stderr, "%s 与 %s 地址区间重叠\n", object->name,
              regions[i].object.name);
      return false;
    }
  }
  regions[nr_regions++] = (MemRegion){
      .base = base,
      .size = size,
      .object = *object,
  };

  LogDevice("region %-9s [" FMT_PADDR ", " FMT_PADDR "]", object->name,
            paddr_bits(base), paddr_bits(base) + size - 1);
  return true;
}

const MemRegion* mem_region_find(paddr_t addr, size_t len) {
  if (len == 0 || paddr_bits(addr) > UINT64_MAX - (len - 1)) return NULL;
  for (int i = 0; i < nr_regions; i++) {
    const MemRegion* region = &regions[i];
    const uint64_t bits = paddr_bits(addr);
    const uint64_t base = paddr_bits(region->base);
    if (bits >= base && bits - base < region->size &&
        len <= region->size - (size_t)(bits - base)) {
      return region;
    }
  }
  return NULL;
}

void mem_region_reset(void) { nr_regions = 0; }

int mem_region_count(void) { return nr_regions; }

const MemRegion* mem_region_at(int index) {
  if (index < 0 || index >= nr_regions) return NULL;
  return &regions[index];
}
