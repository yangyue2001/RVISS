/*
 * SPDX-FileCopyrightText: 2026 ECOS Team <ecos-all@ict.ac.cn>
 *
 * SPDX-License-Identifier: MulanPSL-2.0
 */

#ifndef RVISS_MEMORY_REGION_H
#define RVISS_MEMORY_REGION_H

#include <common.h>

/*
 * A MemObject has no base address. The board supplies storage; device
 * initialization resets the instance and sets ctx and the access callbacks.
 * Read/write transfer len bytes in address order starting at offset.
 * Debug reads require peek, which must not consume input or acknowledge IRQs.
 */

typedef struct MemObject {
  const char *name;
  void *ctx;
  bool (*read)(void *ctx, size_t offset, size_t len, uint8_t *dst);
  bool (*peek)(void *ctx, size_t offset, size_t len, uint8_t *dst);
  bool (*write)(void *ctx, size_t offset, size_t len, const uint8_t *src);
} MemObject;

/* The board assigns a class to each region. The CPU enforces access rules. */
typedef enum { PMA_MMIO, PMA_MEMORY } PmaType;

typedef struct MemRegion {
  paddr_t base;
  size_t size;
  PmaType pma;
  MemObject object;
  /* A wrapped direction must go through its callback. */
  const uint8_t *direct_read;
  uint8_t *direct_write;
} MemRegion;

/* Copy object. Its name and ctx must outlive the mapping. */
bool mem_region_add(paddr_t base, size_t size, PmaType pma,
                    const MemObject *object);
const MemRegion *mem_region_find(paddr_t addr, size_t len);
/* Wrap mapped callbacks of one class before executing the first tick. */
void mem_region_wrap(PmaType pma,
                     void (*wrap)(paddr_t base, MemObject *object));
/* Clear all mappings without freeing the objects. */
void mem_region_reset(void);

#endif /* RVISS_MEMORY_REGION_H */
