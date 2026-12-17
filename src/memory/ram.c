/*
 * SPDX-FileCopyrightText: 2026 ECOS Team <ecos-all@ict.ac.cn>
 *
 * SPDX-License-Identifier: MulanPSL-2.0
 */

#include <common.h>
#include <common/log.h>
#include <common/mapping.h>
#include <memory/paddr.h>
#include <memory/region.h>

/*
 * The board supplies the base and length when it maps the RAM MemObject.
 */

paddr_t mem_base;
size_t mem_size;

static uint8_t *ram;

bool mem_init(paddr_t base, size_t size) {
  if (size == 0 || size > UINT64_MAX - paddr_bits(base))
    return false;
  /* Release the previous mapping before reinitializing RAM. */
  if (ram != NULL)
    mem_shutdown();
  ram = host_mmap_anon(size);
  if (ram == NULL) {
    Loge("failed to allocate %zu MiB of RAM", size >> 20);
    return false;
  }
  mem_base = base;
  mem_size = size;
  /* Demand-zero pages let us export the board layout without touching all of
   * RAM. */
  Log("memory: %zu MiB @ " FMT_PADDR, size >> 20, paddr_bits(base));
  return true;
}

void mem_shutdown(void) {
  if (ram != NULL) {
    host_munmap(ram, mem_size);
    ram = NULL;
  }
  mem_size = 0;
}

uint8_t *mem_host_ptr(paddr_t addr) {
  Assert(mem_in_ram(addr, 1), "address " FMT_PADDR " is outside RAM",
         paddr_bits(addr));
  return ram + paddr_distance(addr, mem_base);
}

static bool ram_range_ok(size_t offset, size_t len) {
  return len > 0 && offset < mem_size && len <= mem_size - offset;
}

static bool ram_read(void *ctx, size_t offset, size_t len, uint8_t *dst) {
  (void)ctx;
  Assert(ram != NULL && dst != NULL, "null RAM or read buffer");
  if (!ram_range_ok(offset, len))
    return false;
  memcpy(dst, ram + offset, len);
  return true;
}

static bool ram_write(void *ctx, size_t offset, size_t len,
                      const uint8_t *src) {
  (void)ctx;
  Assert(ram != NULL && src != NULL, "null RAM or write buffer");
  if (!ram_range_ok(offset, len))
    return false;
  memcpy(ram + offset, src, len);
  return true;
}

bool mem_install_ram(paddr_t base, size_t size) {
  Assert(ram != NULL, "null RAM");
  if (size == 0 || !paddr_equal(base, mem_base) || size != mem_size)
    return false;
  MemObject object = {
      .name = "ram", .read = ram_read, .peek = ram_read, .write = ram_write};
  return mem_region_add(base, size, PMA_MEMORY, &object);
}
