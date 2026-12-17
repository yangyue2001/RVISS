/*
 * SPDX-FileCopyrightText: 2026 ECOS Team <ecos-all@ict.ac.cn>
 *
 * SPDX-License-Identifier: MulanPSL-2.0
 */

#include <device/timer/clint.h>

#include "../machine.h"

static MemObject clint_create(const MachineNode *node, unsigned index) {
  static Clint clint;
  (void)node;
  (void)index;
  return clint_init(&clint, MACHINE_TICKS_PER_MTIME);
}

static void clint_advance(void *ctx) { clint_tick(ctx); }

const BoardPart clint_part = {
    .type = "clint",
    .mmio_size = CLINT_MMIO_SIZE,
    .max_instances = 1,
    .init = clint_create,
    .tick = clint_advance,
};
