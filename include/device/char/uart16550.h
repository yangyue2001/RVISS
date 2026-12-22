/*
 * SPDX-FileCopyrightText: 2026 ECOS Team <ecos-all@ict.ac.cn>
 *
 * SPDX-License-Identifier: MulanPSL-2.0
 */

#ifndef RVISS_DEVICE_CHAR_UART16550_H
#define RVISS_DEVICE_CHAR_UART16550_H

#include <memory/region.h>

/*
 * uart16550_init resets one UART and returns its MMIO interface.
 * The board provides transmit, assigns the base and samples the IRQ.
 * The host supplies bytes through receive, independently of MMIO.
 */

#define UART16550_MMIO_SIZE UINT64_C(0x100)
#define UART16550_FIFO_SIZE 16

typedef struct Uart16550 {
  void (*transmit)(void *opaque, uint8_t byte);
  void *transmit_opaque;
  unsigned reg_shift;
  uint8_t dll, dlm, ier, fcr, lcr, mcr, scr, msr;
  uint8_t fifo[UART16550_FIFO_SIZE], head, count;
  bool overrun, thre_pending, timeout;
  uint32_t input_hz, timebase_hz;
  uint64_t rx_idle, rx_timeout_ticks;
} Uart16550;

/* input_hz sets the baud rate; all timeouts use board ticks. */
MemObject uart16550_init(Uart16550 *uart, uint32_t timebase_hz,
                         uint32_t input_hz);

void uart16550_tick(Uart16550 *uart);
bool uart16550_receive(Uart16550 *uart, uint8_t byte);
unsigned uart16550_rx_capacity(const Uart16550 *uart);
bool uart16550_loopback(const Uart16550 *uart);
bool uart16550_irq_pending(const Uart16550 *uart);

#endif /* RVISS_DEVICE_CHAR_UART16550_H */
