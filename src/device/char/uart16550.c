/*
 * SPDX-FileCopyrightText: 2026 ECOS Team <ecos-all@ict.ac.cn>
 *
 * SPDX-License-Identifier: MulanPSL-2.0
 */

#include <device/char/uart16550.h>
#include <string.h>

static unsigned trigger(const Uart16550 *uart) {
  static const unsigned levels[] = {1, 4, 8, 14};
  return (uart->fcr & 1) ? levels[uart->fcr >> 6] : 1;
}

unsigned uart16550_rx_capacity(const Uart16550 *uart) {
  Assert(uart != NULL, "null UART");
  return ((uart->fcr & 1) ? UART16550_FIFO_SIZE : 1) - uart->count;
}

bool uart16550_loopback(const Uart16550 *uart) {
  Assert(uart != NULL, "null UART");
  return (uart->mcr & 0x10) != 0;
}

static unsigned interrupt_id(const Uart16550 *uart) {
  if ((uart->ier & 4) && uart->overrun)
    return 6;
  if ((uart->ier & 1) && uart->count >= trigger(uart))
    return 4;
  if ((uart->ier & 1) && uart->count && uart->timeout)
    return 12;
  if ((uart->ier & 2) && uart->thre_pending)
    return 2;
  if ((uart->ier & 8) && (uart->msr & 15))
    return 0;
  return 1;
}

bool uart16550_irq_pending(const Uart16550 *uart) {
  Assert(uart != NULL, "null UART");
  /* Zero means modem status; one means no pending interrupt. */
  return interrupt_id(uart) != 1;
}

static void activity(Uart16550 *uart) {
  uart->rx_idle = 0;
  uart->timeout = false;
}

static void update_rx_timeout(Uart16550 *uart) {
  unsigned divisor = uart->dll | ((unsigned)uart->dlm << 8);
  if (divisor == 0)
    divisor = 1;
  /* Frame in half bits: start, 5..8 data bits, optional parity and stop. */
  unsigned frame = 2 * (1 + 5 + (uart->lcr & 3) + ((uart->lcr & 8) != 0));
  frame += (uart->lcr & 4) ? ((uart->lcr & 3) ? 4 : 3) : 2;
  /* Round four character times up to the next logical tick. */
  const unsigned __int128 numerator =
      (unsigned __int128)uart->tick_hz * 4 * frame * 16 * divisor;
  const uint64_t denominator = 2 * (uint64_t)uart->input_hz;
  const unsigned __int128 ticks = (numerator + denominator - 1) / denominator;
  uart->rx_timeout_ticks = ticks > UINT64_MAX ? UINT64_MAX : (uint64_t)ticks;
}

void uart16550_tick(Uart16550 *uart) {
  Assert(uart != NULL, "null UART");
  if ((uart->fcr & 1) && uart->count && !uart->timeout)
    uart->timeout = ++uart->rx_idle >= uart->rx_timeout_ticks;
}

bool uart16550_receive(Uart16550 *uart, uint8_t byte) {
  Assert(uart != NULL, "null UART");
  if (uart16550_rx_capacity(uart) == 0) {
    uart->overrun = true;
    if (!(uart->fcr & 1)) {
      uart->fifo[uart->head] = byte;
      activity(uart);
    }
    return false;
  }
  uart->fifo[(uart->head + uart->count) % UART16550_FIFO_SIZE] = byte;
  uart->count++;
  activity(uart);
  return true;
}

static int uart_reg(const Uart16550 *uart, size_t offset, size_t len) {
  const unsigned width = 1u << uart->reg_shift;
  if (len != width || offset >= 8 * width || (offset & (width - 1)))
    return -1;
  return (int)(offset >> uart->reg_shift);
}

static bool uart_read(void *ctx, size_t offset, size_t len, uint8_t *dst) {
  Uart16550 *uart = ctx;
  const int reg = uart_reg(uart, offset, len);
  if (reg < 0)
    return false;
  memset(dst, 0, len);
  switch (reg) {
  case 0:
    if (uart->lcr & 0x80) {
      dst[0] = uart->dll;
      return true;
    }
    if (uart->count != 0) {
      uint8_t value = uart->fifo[uart->head];
      uart->head = (uart->head + 1) % UART16550_FIFO_SIZE;
      uart->count--;
      activity(uart);
      dst[0] = value;
      return true;
    }
    return true;
  case 1:
    dst[0] = (uart->lcr & 0x80) ? uart->dlm : uart->ier;
    return true;
  case 2: {
    unsigned id = interrupt_id(uart);
    dst[0] = id | ((uart->fcr & 1) ? 0xc0 : 0);
    if (id == 2) {
      uart->thre_pending = false;
    }
    return true;
  }
  case 3:
    dst[0] = uart->lcr;
    return true;
  case 4:
    dst[0] = uart->mcr;
    return true;
  case 5:
    dst[0] = 0x60 | (uart->count != 0) | (uart->overrun ? 2 : 0);
    uart->overrun = false;
    return true;
  case 6: {
    uint8_t value = uart->msr;
    uart->msr &= 0xf0;
    dst[0] = value;
    return true;
  }
  case 7:
    dst[0] = uart->scr;
    return true;
  default:
    panic("unknown decoded UART register %d", reg);
  }
}

/* All read side effects are local to the register/FIFO state in this struct. */
static bool uart_peek(void *ctx, size_t offset, size_t len, uint8_t *dst) {
  Uart16550 snapshot = *(const Uart16550 *)ctx;
  return uart_read(&snapshot, offset, len, dst);
}

static bool uart_write(void *ctx, size_t offset, size_t len,
                       const uint8_t *src) {
  Uart16550 *uart = ctx;
  const int reg = uart_reg(uart, offset, len);
  if (reg < 0)
    return false;
  uint8_t value = src[0];
  switch (reg) {
  case 0:
    if (uart->lcr & 0x80) {
      uart->dll = value;
      update_rx_timeout(uart);
    } else {
      /* Transmit immediately, leaving both holding and shift registers empty.
       */
      uart->thre_pending = false;
      if (uart->mcr & 0x10)
        uart16550_receive(uart, value);
      else if (uart->transmit)
        uart->transmit(uart->transmit_opaque, value);
      uart->thre_pending = true;
    }
    break;
  case 1:
    if (uart->lcr & 0x80) {
      uart->dlm = value;
      update_rx_timeout(uart);
    } else {
      value &= 15;
      if ((value ^ uart->ier) & 2)
        uart->thre_pending = (value & 2) != 0;
      uart->ier = value;
    }
    break;
  case 2:
    if (!(value & 1))
      value = 0;
    if (((value ^ uart->fcr) & 1) || (value & 2)) {
      uart->count = 0;
      uart->head = 0;
      activity(uart);
    }
    if (((value ^ uart->fcr) & 1) || (value & 4))
      uart->thre_pending = true;
    uart->fcr = value & 0xc9;
    break;
  case 3:
    uart->lcr = value;
    update_rx_timeout(uart);
    break;
  case 4: {
    uart->mcr = value & 31;
    uint8_t status =
        (uart->mcr & 0x10)
            ? (uint8_t)(((uart->mcr & 2) << 3) | ((uart->mcr & 1) << 5) |
                        ((uart->mcr & 4) << 4) | ((uart->mcr & 8) << 4))
            : 0xb0;
    uint8_t changed = (status ^ uart->msr) & 0xf0;
    uint8_t delta = (changed >> 4) & 0xb;
    if ((changed & 0x40) && !(status & 0x40))
      delta |= 4;
    uart->msr = status | (uart->msr & 15) | delta;
    break;
  }
  case 7:
    uart->scr = value;
    break;
  default:
    break;
  }
  return true;
}

MemObject uart16550_init(Uart16550 *uart, uint64_t tick_hz, uint32_t input_hz) {
  Assert(uart != NULL && tick_hz && input_hz,
         "invalid UART instance or clock rate");
  *uart = (Uart16550){
      .dll = 1, .msr = 0xb0, .tick_hz = tick_hz, .input_hz = input_hz};
  update_rx_timeout(uart);
  return (MemObject){
      .name = "uart16550",
      .ctx = uart,
      .read = uart_read,
      .peek = uart_peek,
      .write = uart_write,
  };
}
