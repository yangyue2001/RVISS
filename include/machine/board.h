/*
 * SPDX-FileCopyrightText: 2026 ECOS Team <ecos-all@ict.ac.cn>
 *
 * SPDX-License-Identifier: MulanPSL-2.0
 */

#ifndef RVISS_MACHINE_BOARD_H
#define RVISS_MACHINE_BOARD_H

#include <common.h>

#define MACHINE_NODE_MAX 16

typedef struct {
  char type[32];
  char id[32]; /* Empty for anonymous instances */
  paddr_t base;
  unsigned irq;       /* PLIC source, or 0 if disconnected */
  uint32_t clock_hz;  /* 16550 input clock */
  unsigned reg_shift; /* Log2 of 16550 register spacing in bytes */
} MachineNode;

typedef struct MachineConfig {
  char name[64];
  char console[32]; /* UART ID; defaults to the first UART */

  paddr_t ram_base;
  size_t ram_size;
  vaddr_t reset_pc;
  unsigned hart_count;
  uint32_t timebase_hz;

  MachineNode node[MACHINE_NODE_MAX];
  int nr_node;
} MachineConfig;

#endif /* RVISS_MACHINE_BOARD_H */
