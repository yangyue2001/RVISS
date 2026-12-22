/*
 * SPDX-FileCopyrightText: 2026 ECOS Team <ecos-all@ict.ac.cn>
 *
 * SPDX-License-Identifier: MulanPSL-2.0
 */

#include <device/intc/plic.h>

#include "../internal.h"

static MemObject plic_create(const MachineNode *node, unsigned index) {
  static Plic plic;
  (void)node;
  (void)index;
  return plic_init(&plic);
}

const BoardPart plic_part = {
    .type = "plic",
    .mmio_size = PLIC_MMIO_SIZE,
    .max_instances = 1,
    .init = plic_create,
};
