/*
 * SPDX-FileCopyrightText: 2026 ECOS Team <ecos-all@ict.ac.cn>
 *
 * SPDX-License-Identifier: MulanPSL-2.0
 */

#include <device/char/uart16550.h>

#include "../machine.h"

/* 所有串口连接输出，第一路同时接收控制台输入。 */
Uart16550* machine_bind_console(void (*transmit)(void*, uint8_t)) {
  Uart16550* first = NULL;
  for (int i = 0; i < mem_region_count(); i++) {
    const MemObject* obj = &mem_region_at(i)->object;
    if (strcmp(obj->name, "uart16550") != 0) continue;
    Uart16550* uart = obj->ctx;
    uart->transmit = transmit;
    if (!first) first = uart;
  }
  return first;
}

static Uart16550 uarts[8];

static bool uart_map(const MachineNode* node, unsigned index) {
  Uart16550* uart = &uarts[index];
  MemObject object = uart16550_init(uart);
  uart->reg_shift = node->reg_shift;
  return machine_map(node->base, UART16550_MMIO_SIZE, &object);
}

static void uart_register(void) __attribute__((constructor));
static void uart_register(void) {
  static const BoardPart part = {
      .name = "uart16550",
      .max_instances = ARRLEN(uarts),
      .map = uart_map,
  };
  machine_add_part(&part);
}
