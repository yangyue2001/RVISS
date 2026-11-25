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
  if (console_uart == NULL) {
    Assert(host_uart_input_init(rt_cfg.uart_record, rt_cfg.uart_replay),
           "UART input initialization failed");
  }
  MemObject object = uart16550_init();
  Uart16550* uart = object.ctx;
  machine_map(node->base, UART16550_MMIO_SIZE, &object);
  uart->transmit = uart_transmit;
  if (console_uart == NULL) console_uart = uart;
}

static void uart_poll(void) {
  Uart16550* uart = console_uart;
  Assert(uart != NULL, "控制台 UART 为空");
  if ((!rt_cfg.uart_stdin && !host_uart_replaying()) ||
      uart16550_loopback(uart))
    return;
  if (!host_uart_replaying() && sim.event_seq % 1024) return;
  uint8_t bytes[16];
  int count =
      host_uart_input(sim.event_seq, bytes, uart16550_rx_capacity(uart));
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
      .map = uart_map,
      .poll = uart_poll,
  };
  machine_add_part(&part);
}
