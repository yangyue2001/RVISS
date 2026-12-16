/*
 * SPDX-FileCopyrightText: 2026 ECOS Team <ecos-all@ict.ac.cn>
 *
 * SPDX-License-Identifier: MulanPSL-2.0
 */

#include <common.h>
#include <memory/region.h>
#include <common/mapping.h>
#include <memory/paddr.h>
#include <common/log.h>

/*
 * RAM 是一块普通 MemObject。基址和长度由板卡在登记时给出，不放进对象里。
 */

paddr_t mem_base;
size_t mem_size;

static uint8_t* ram;

bool mem_init(paddr_t base, size_t size) {
  if (size == 0 || size > UINT64_MAX - paddr_bits(base)) return false;
  /* 再次初始化先丢掉旧映射，避免 ref 重建时泄漏上一块 RAM。 */
  if (ram != NULL) mem_shutdown();
  ram = host_mmap_anon(size);
  if (ram == NULL) {
    Loge("内存分配失败：%zu MiB", size >> 20);
    return false;
  }
  mem_base = base;
  mem_size = size;
  /* 匿名映射已清零。按需分配页面，导出板卡布局时无需触碰整个 RAM。 */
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

uint8_t* mem_host_ptr(paddr_t addr) {
  Assert(mem_in_ram(addr, 1), "地址 " FMT_PADDR " 不在 RAM 内",
         paddr_bits(addr));
  return ram + paddr_distance(addr, mem_base);
}

static bool ram_range_ok(size_t offset, size_t len) {
  return len > 0 && offset < mem_size && len <= mem_size - offset;
}

static bool ram_read(void* ctx, size_t offset, size_t len, uint8_t* dst) {
  (void)ctx;
  Assert(ram != NULL && dst != NULL, "RAM 或读缓冲区为空");
  if (!ram_range_ok(offset, len)) return false;
  memcpy(dst, ram + offset, len);
  return true;
}

static bool ram_write(void* ctx, size_t offset, size_t len,
                      const uint8_t* src) {
  (void)ctx;
  Assert(ram != NULL && src != NULL, "RAM 或写缓冲区为空");
  if (!ram_range_ok(offset, len)) return false;
  memcpy(ram + offset, src, len);
  return true;
}

bool mem_install_ram(paddr_t base, size_t size) {
  Assert(ram != NULL, "RAM 为空");
  if (size == 0 || !paddr_equal(base, mem_base) || size != mem_size)
    return false;
  MemObject object = {.name = "ram",
                      .is_ram = true,
                      .read = ram_read,
                      .peek = ram_read,
                      .write = ram_write};
  return mem_region_add(base, size, &object);
}
