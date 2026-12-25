/*
 * SPDX-FileCopyrightText: 2026 ECOS Team <ecos-all@ict.ac.cn>
 *
 * SPDX-License-Identifier: MulanPSL-2.0
 */

#ifndef RVISS_MEMORY_RAM_H
#define RVISS_MEMORY_RAM_H

#include <memory/region.h>

/* The board owns the storage and assigns its guest address separately. */
typedef struct {
  uint8_t *data;
  size_t size;
} Ram;

/* Start with a zeroed instance. Keep data and size stable while mapped;
 * remove the mappings before destroying the RAM. */
bool ram_init(Ram *ram, size_t size);
void ram_destroy(Ram *ram);
MemObject ram_object(Ram *ram);

#endif /* RVISS_MEMORY_RAM_H */
