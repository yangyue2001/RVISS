/*
 * SPDX-FileCopyrightText: 2026 ECOS Team <ecos-all@ict.ac.cn>
 *
 * SPDX-License-Identifier: MulanPSL-2.0
 */

#include <device/char/uart16550.h>
#include <host/host.h>
#include <util/config.h>
#include <util/log.h>
#include <util/state.h>

#include "../machine.h"

/*
 * 16550 的板级部分。可以有多路。
 * 第一路是控制台，poll 从宿主读入。
 */

static Uart16550* console_uart;

static void uart_transmit(void* opaque, uint8_t byte) {
  (void)opaque;
  putchar(byte);
  fflush(stdout);
}

static void uart_map(const MachineNode* node) {
  MemObject object = uart16550_init();
  Uart16550* uart = object.ctx;
  uart->reg_shift = node->reg_shift;
  machine_map(node->base, UART16550_MMIO_SIZE, &object);
  uart->transmit = uart_transmit;
  if (console_uart == NULL) console_uart = uart;
}

static void uart_poll(void) {
  Uart16550* uart = console_uart;
  Assert(uart != NULL, "控制台 UART 为空");
  if (!rt_cfg.uart_stdin || uart16550_loopback(uart)) return;
  /* 限制宿主系统调用频率。每 1024 步查询一次 stdin。 */
  static unsigned polls_until_read;
  if (polls_until_read) {
    polls_until_read--;
    return;
  }
  polls_until_read = 1023;
  uint8_t bytes[16];
  int count = host_stdin_read(bytes, uart16550_rx_capacity(uart));
  if (count < 0) {
    sim.state = SIM_ABORTED;
    Loge("UART host input failed");
    return;
  }
  for (int i = 0; i < count; i++) uart16550_receive(uart, bytes[i]);
}

static void uart_register(void) __attribute__((constructor));
static void uart_register(void) {
  static const BoardPart part = {
      .name = "uart16550",
      .max_instances = UART16550_MAX_INSTANCES,
      .map = uart_map,
      .poll = uart_poll,
  };
  machine_add_part(&part);
}
