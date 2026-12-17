/*
 * SPDX-FileCopyrightText: 2026 ECOS Team <ecos-all@ict.ac.cn>
 *
 * SPDX-License-Identifier: MulanPSL-2.0
 */

#include <common/mapping.h>
#include <memory/ram.h>

bool ram_init(Ram *ram, size_t size) {
  if (!size || ram->data)
    return false;
  ram->data = host_mmap_anon(size);
  if (!ram->data)
    return false;
  ram->size = size;
  return true;
}

void ram_destroy(Ram *ram) {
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
  memcpy(dst, ram->data + offset, len);
  return true;
}

static bool ram_write(void *ctx, size_t offset, size_t len,
                      const uint8_t *src) {
  Ram *ram = ctx;
  Assert(src != NULL, "null RAM write buffer");
  if (!ram_range_ok(ram, offset, len))
    return false;
  memcpy(ram->data + offset, src, len);
  return true;
}

MemObject ram_object(Ram *ram) {
  return (MemObject){.name = "ram",
                     .ctx = ram,
                     .read = ram_read,
                     .peek = ram_read,
                     .write = ram_write};
}
