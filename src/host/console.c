/*
 * SPDX-FileCopyrightText: 2026 ECOS Team <ecos-all@ict.ac.cn>
 *
 * SPDX-License-Identifier: MulanPSL-2.0
 */

#include <device/char/uart16550.h>
#include <host/host.h>
#include <host/monitor.h>
#include <stdio.h>

#include "../machine/machine.h"

static Uart16550 *console_uart;
static unsigned polls_until_read;

static void uart_transmit(void *opaque, uint8_t byte) {
  (void)opaque;
  if (putchar(byte) == EOF || fflush(stdout) == EOF) {
    perror("UART host output");
    host_request_error();
  }
}

void host_console_init(void) {
  console_uart = machine_console_uart();
  if (console_uart)
    console_uart->transmit = uart_transmit;
  polls_until_read = 0;
}

bool host_console_poll(void) {
  Uart16550 *uart = console_uart;
  if (!uart || uart16550_loopback(uart))
    return true;
  /* Poll stdin every 1024 steps to limit host system calls. */
  if (polls_until_read) {
    polls_until_read--;
    return true;
  }
  polls_until_read = 1023;
  uint8_t bytes[UART16550_FIFO_SIZE];
  int count = host_stdin_read(bytes, uart16550_rx_capacity(uart));
  if (count < 0) {
    perror("UART host input");
    return false;
  }
  for (int i = 0; i < count; i++)
    uart16550_receive(uart, bytes[i]);
  return true;
}
