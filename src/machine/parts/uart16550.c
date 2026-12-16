/*
 * SPDX-FileCopyrightText: 2026 ECOS Team <ecos-all@ict.ac.cn>
 *
 * SPDX-License-Identifier: MulanPSL-2.0
 */

#include <device/char/uart16550.h>

#include "../machine.h"

#define UART_INPUT_HZ 3686400

static Uart16550 uarts[8];

static MemObject uart_create(const MachineNode* node, unsigned index) {
  Uart16550* uart = &uarts[index];
  MemObject object = uart16550_init(uart, MACHINE_TICK_HZ, UART_INPUT_HZ);
  uart->reg_shift = node->reg_shift;
  return object;
}

static void uart_advance(unsigned index) { uart16550_tick(&uarts[index]); }

static bool uart_irq_level(unsigned index) {
  return uart16550_irq_pending(&uarts[index]);
}

static void uart_register(void) __attribute__((constructor));
static void uart_register(void) {
  static const BoardPart part = {
      .type = "uart16550",
      .mmio_size = UART16550_MMIO_SIZE,
      .max_instances = ARRLEN(uarts),
      .init = uart_create,
      .tick = uart_advance,
      .irq_level = uart_irq_level,
  };
  machine_add_part(&part);
}
