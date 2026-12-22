/*
 * SPDX-FileCopyrightText: 2026 ECOS Team <ecos-all@ict.ac.cn>
 *
 * SPDX-License-Identifier: MulanPSL-2.0
 */

#include <device/char/uart16550.h>
#include <machine/machine.h>

#include "../internal.h"

enum { UART_DEFAULT_INPUT_HZ = 3686400 };
static Uart16550 uarts[8];

static MemObject uart_create(const MachineNode *node, unsigned index) {
  Uart16550 *uart = &uarts[index];
  const uint32_t clock =
      node->clock_hz ? node->clock_hz : UART_DEFAULT_INPUT_HZ;
  MemObject object = uart16550_init(uart, machine_config()->timebase_hz, clock);
  uart->reg_shift = node->reg_shift;
  return object;
}

static void uart_advance(void *ctx) { uart16550_tick(ctx); }

static bool uart_irq_level(const void *ctx) {
  return uart16550_irq_pending(ctx);
}

const BoardPart uart16550_part = {
    .type = "uart16550",
    .mmio_size = UART16550_MMIO_SIZE,
    .max_instances = ARRLEN(uarts),
    .init = uart_create,
    .tick = uart_advance,
    .irq_level = uart_irq_level,
};
