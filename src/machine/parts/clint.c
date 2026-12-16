/*
 * SPDX-FileCopyrightText: 2026 ECOS Team <ecos-all@ict.ac.cn>
 *
 * SPDX-License-Identifier: MulanPSL-2.0
 */

#include <device/timer/clint.h>

#include "../machine.h"

static Clint clint;

static MemObject clint_create(const MachineNode* node, unsigned index) {
  (void)node;
  (void)index;
  return clint_init(&clint, MACHINE_TICKS_PER_MTIME);
}

static void clint_advance(unsigned index) {
  (void)index;
  clint_tick(&clint);
}

static void clint_register(void) __attribute__((constructor));
static void clint_register(void) {
  static const BoardPart part = {
      .type = "clint",
      .mmio_size = CLINT_MMIO_SIZE,
      .max_instances = 1,
      .init = clint_create,
      .tick = clint_advance,
  };
  machine_add_part(&part);
}
