/*
 * SPDX-FileCopyrightText: 2026 ECOS Team <ecos-all@ict.ac.cn>
 *
 * SPDX-License-Identifier: MulanPSL-2.0
 */

#include <cpu/cpu.h>
#include <device/char/uart16550.h>
#include <device/intc/plic.h>
#include <device/timer/clint.h>
#include <autoconf.h>

#include "machine.h"

#ifdef CONFIG_HAS_CLINT
static const Clint* clint;
#endif
#ifdef CONFIG_HAS_PLIC
static Plic* plic;
#ifdef CONFIG_HAS_UART16550
static struct {
  const Uart16550* uart;
  unsigned source;
} uart_irqs[MACHINE_NODE_MAX];
static int nr_uart_irqs;
#endif
#endif

bool machine_connect_irqs(const MachineConfig* cfg) {
#ifdef CONFIG_HAS_CLINT
  clint = machine_device("clint", NULL);
#endif
#ifdef CONFIG_HAS_PLIC
  plic = machine_device("plic", NULL);
#ifdef CONFIG_HAS_UART16550
  nr_uart_irqs = 0;
#endif
#endif
  for (int i = 0; i < cfg->nr_node; i++) {
    const MachineNode* node = &cfg->node[i];
    if (node->irq == 0) continue;
#if defined(CONFIG_HAS_PLIC) && defined(CONFIG_HAS_UART16550)
    if (plic && strcmp(node->type, "uart16550") == 0 &&
        node->irq < PLIC_NR_SOURCES) {
      uart_irqs[nr_uart_irqs].uart = mem_region_find(node->base, 1)->object.ctx;
      uart_irqs[nr_uart_irqs].source = node->irq;
      nr_uart_irqs++;
      continue;
    }
#endif
    fprintf(stderr, "%s: 无法将 %s 接到 PLIC 源 %u\n", cfg->name, node->type,
            node->irq);
    return false;
  }
  return true;
}

HartInputs machine_sample_inputs(unsigned hart) {
  (void)hart;
  HartInputs inputs = {0};
#ifdef CONFIG_HAS_CLINT
  inputs.time = clint ? clint->mtime : 0;
  inputs.msip = clint && clint_msip_level(clint, hart);
  inputs.mtip = clint && clint_mtip_level(clint, hart);
#endif
#ifdef CONFIG_HAS_PLIC
#ifdef CONFIG_HAS_UART16550
  if (plic) {
    for (int i = 0; i < nr_uart_irqs; i++) {
      if (uart16550_irq_pending(uart_irqs[i].uart))
        plic_set_source(plic, uart_irqs[i].source);
    }
  }
#endif
  inputs.meip = plic && plic_irq_level(plic, 2 * hart);
  inputs.seip = plic && plic_irq_level(plic, 2 * hart + 1);
#endif
  return inputs;
}
