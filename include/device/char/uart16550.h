/*
 * SPDX-FileCopyrightText: 2026 ECOS Team <ecos-all@ict.ac.cn>
 *
 * SPDX-License-Identifier: MulanPSL-2.0
 */

#ifndef RVISS_DEVICE_CHAR_UART16550_H
#define RVISS_DEVICE_CHAR_UART16550_H

#include <memory/region.h>

/*
 * 一个 16550 实例。uart16550_init 复位并返回 MMIO 接口。
 * 板卡填写 transmit 并采样中断电平。
 * 基址不在这里。receive 是宿主把字节送进来，不是 MMIO。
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
  uint32_t input_hz;
  uint64_t tick_hz;
  uint64_t rx_idle, rx_timeout_ticks;
} Uart16550;

/* tick_hz 是模拟时间的单位频率，input_hz 是串口分频器的输入频率。 */
MemObject uart16550_init(Uart16550 *uart, uint64_t tick_hz, uint32_t input_hz);

void uart16550_tick(Uart16550 *uart);
bool uart16550_receive(Uart16550 *uart, uint8_t byte);
unsigned uart16550_rx_capacity(const Uart16550 *uart);
bool uart16550_loopback(const Uart16550 *uart);
bool uart16550_irq_pending(const Uart16550 *uart);

#endif /* RVISS_DEVICE_CHAR_UART16550_H */
