/*
 * SPDX-FileCopyrightText: 2026 ECOS Team <ecos-all@ict.ac.cn>
 *
 * SPDX-License-Identifier: MulanPSL-2.0
 */

#include <device/timer/clint.h>

#include "../machine.h"

static bool clint_map(const MachineNode* node, unsigned index) {
  static Clint clint;
  (void)index;
  MemObject object = clint_init(&clint, MACHINE_TICKS_PER_MTIME);
  return machine_map(node->base, CLINT_MMIO_SIZE, &object);
}

static void clint_register(void) __attribute__((constructor));
static void clint_register(void) {
  static const BoardPart part = {
      .name = "clint",
      .max_instances = 1,
      .map = clint_map,
  };
  machine_add_part(&part);
}
