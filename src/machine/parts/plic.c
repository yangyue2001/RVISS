/*
 * SPDX-FileCopyrightText: 2026 ECOS Team <ecos-all@ict.ac.cn>
 *
 * SPDX-License-Identifier: MulanPSL-2.0
 */

#include <device/intc/plic.h>

#include "../machine.h"

static bool plic_map(const MachineNode* node, unsigned index) {
  static Plic plic;
  (void)index;
  MemObject object = plic_init(&plic);
  return machine_map(node->base, PLIC_MMIO_SIZE, &object);
}

static void plic_register(void) __attribute__((constructor));
static void plic_register(void) {
  static const BoardPart part = {
      .name = "plic",
      .max_instances = 1,
      .map = plic_map,
  };
  machine_add_part(&part);
}
