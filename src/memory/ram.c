/*
 * SPDX-FileCopyrightText: 2026 ECOS Team <ecos-all@ict.ac.cn>
 *
 * SPDX-License-Identifier: MulanPSL-2.0
 */

#include "ram_internal.h"
#include <common/mapping.h>
#include <memory/ram.h>

bool ram_init(Ram *ram, size_t size) {
  Assert(ram != NULL, "ram_init: missing RAM");
  Assert(ram->data == NULL, "ram_init: RAM already initialized");
  if (!size)
    return false;
  ram->data = host_mmap_anon(size);
  if (!ram->data)
    return false;
  ram->size = size;
  return true;
}

void ram_destroy(Ram *ram) {
  Assert(ram != NULL, "ram_destroy: missing RAM");
  if (ram->data)
    host_munmap(ram->data, ram->size);
  *ram = (Ram){0};
}

static bool ram_range_ok(const Ram *ram, size_t offset, size_t len) {
  return len && offset < ram->size && len <= ram->size - offset;
}

static bool ram_read(void *ctx, size_t offset, size_t len, uint8_t *dst) {
  const Ram *ram = ctx;
  Assert(dst != NULL, "null RAM read buffer");
  if (!ram_range_ok(ram, offset, len))
    return false;
  ram_copy(dst, ram->data + offset, len);
  return true;
}

static bool ram_write(void *ctx, size_t offset, size_t len,
                      const uint8_t *src) {
  Ram *ram = ctx;
  Assert(src != NULL, "null RAM write buffer");
  if (!ram_range_ok(ram, offset, len))
    return false;
  ram_copy(ram->data + offset, src, len);
  return true;
}

uint8_t *ram_direct_data(const MemObject *object, size_t size) {
  /* A prepared span is sufficient only if the entire mapping fits. */
  if (object->read != ram_read || object->write != ram_write)
    return NULL;
  const Ram *ram = object->ctx;
  return size <= ram->size ? ram->data : NULL;
}

MemObject ram_object(Ram *ram) {
  Assert(ram != NULL && ram->data != NULL, "ram_object: RAM not initialized");
  return (MemObject){.name = "ram",
                     .ctx = ram,
                     .read = ram_read,
                     .peek = ram_read,
                     .write = ram_write};
}
