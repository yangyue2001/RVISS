/*
 * SPDX-FileCopyrightText: 2026 ECOS Team <ecos-all@ict.ac.cn>
 *
 * SPDX-License-Identifier: MulanPSL-2.0
 */

#ifndef RVISS_DEVICE_TIMER_CLINT_H
#define RVISS_DEVICE_TIMER_CLINT_H

#include <common.h>
#include <memory/region.h>

/*
 * 板卡提供 CLINT 实例。mtime 所有 hart 共用，分频比由板卡指定。
 * msip、mtimecmp 按 hart 存放。当前只有 hart 0。
 * MMIO 基址不在这里。
 */

#define CLINT_NHART 1
#define CLINT_MMIO_SIZE UINT64_C(0x10000)

typedef struct Clint {
  unsigned divider, ticks_per_mtime;
  uint64_t mtime;
  uint64_t mtimecmp[CLINT_NHART];
  uint32_t msip[CLINT_NHART];
} Clint;

MemObject clint_init(Clint *dev, unsigned ticks_per_mtime);

void clint_tick(Clint *dev);

/* 只读输出电平；hart 为 CLINT 的 hart 索引。 */
bool clint_msip_level(const Clint *dev, unsigned hart);
bool clint_mtip_level(const Clint *dev, unsigned hart);

#endif /* RVISS_DEVICE_TIMER_CLINT_H */
