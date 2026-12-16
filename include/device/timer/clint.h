/*
 * SPDX-FileCopyrightText: 2026 ECOS Team <ecos-all@ict.ac.cn>
 *
 * SPDX-License-Identifier: MulanPSL-2.0
 */

#ifndef RVISS_DEVICE_TIMER_CLINT_H
#define RVISS_DEVICE_TIMER_CLINT_H

#include <common.h>
#include <device/device.h>

/*
 * CLINT 全局唯一。mtime 所有 hart 共用，每 128 个逻辑 tick 加 1。
 * msip、mtimecmp 按 hart 存放。当前只有 hart 0。
 * MMIO 基址不在这里。
 */

#define CLINT_NHART 1
#define CLINT_MMIO_SIZE UINT64_C(0x10000)

typedef struct Clint {
  unsigned divider;
  uint64_t mtime;
  uint64_t mtimecmp[CLINT_NHART];
  uint32_t msip[CLINT_NHART];
} Clint;

MemObject clint_init(void);

/* 只读输出电平；hart 为 CLINT 的 hart 索引。 */
bool clint_msip_level(const Clint* dev, unsigned hart);
bool clint_mtip_level(const Clint* dev, unsigned hart);
uint64_t clint_mtime_now(void);

#endif /* RVISS_DEVICE_TIMER_CLINT_H */
