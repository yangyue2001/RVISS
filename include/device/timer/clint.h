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
 * All harts share mtime; the board supplies the CLINT and clock divisor.
 * Each hart has its own msip and mtimecmp. Only hart 0 is present today.
 * The board assigns the MMIO base address.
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

/* Read the output level for the given CLINT hart index. */
bool clint_msip_level(const Clint *dev, unsigned hart);
bool clint_mtip_level(const Clint *dev, unsigned hart);

#endif /* RVISS_DEVICE_TIMER_CLINT_H */
