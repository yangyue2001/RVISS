/*
 * SPDX-FileCopyrightText: 2026 ECOS Team <ecos-all@ict.ac.cn>
 *
 * SPDX-License-Identifier: MulanPSL-2.0
 */

#ifndef RVISS_MEMORY_REGION_H
#define RVISS_MEMORY_REGION_H

#include <common.h>

/*
 * MemObject 是一块可映射对象，不保存基址。
 * 板卡提供设备存储，设备 init 复位实例并填好 ctx 和访问接口。
 * read/write 传输从 offset 起按地址递增的 len 个字节，缓冲区由调用方提供。
 * peek 只观察，不得消耗输入或确认中断；未提供时拒绝调试读取。
 */

typedef struct MemObject {
  const char* name;
  void* ctx;
  bool (*read)(void* ctx, size_t offset, size_t len, uint8_t* dst);
  bool (*peek)(void* ctx, size_t offset, size_t len, uint8_t* dst);
  bool (*write)(void* ctx, size_t offset, size_t len, const uint8_t* src);
} MemObject;

/* 板级按物理区域指定类别，访问规则由 CPU 实现。 */
typedef enum { PMA_MMIO, PMA_MEMORY } PmaType;

typedef struct MemRegion {
  paddr_t base;
  size_t size;
  PmaType pma;
  MemObject object;
} MemRegion;

/* 拷贝 object。name 和 ctx 必须在区域存活期间保持有效。 */
bool mem_region_add(paddr_t base, size_t size, PmaType pma,
                    const MemObject* object);
const MemRegion* mem_region_find(paddr_t addr, size_t len);
int mem_region_count(void);
const MemRegion* mem_region_at(int index);
/* 清空区域表。不释放对象；下一次登记从空表开始。 */
void mem_region_reset(void);

#endif /* RVISS_MEMORY_REGION_H */
