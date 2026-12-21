/*
 * SPDX-FileCopyrightText: 2026 ECOS Team <ecos-all@ict.ac.cn>
 *
 * SPDX-License-Identifier: MulanPSL-2.0
 */

#include <autoconf.h>
#include <cpu/cpu.h>
#include <device/intc/plic.h>
#include <device/timer/clint.h>
#include <stdio.h>

#include "machine.h"

#ifdef CONFIG_HAS_CLINT
_Static_assert(CLINT_NHART >= MACHINE_HART_MAX,
               "CLINT must cover every board hart");
static const Clint *clint;
#endif
#ifdef CONFIG_HAS_PLIC
_Static_assert(PLIC_NR_CONTEXTS >= 2 * MACHINE_HART_MAX,
               "PLIC needs M and S contexts for every board hart");
static Plic *plic;
static struct {
  bool (*level)(const void *ctx);
  const void *ctx;
  unsigned source;
} lines[MACHINE_NODE_MAX];
static int nr_lines;
#endif

void machine_disconnect_irqs(void) {
#ifdef CONFIG_HAS_CLINT
  clint = NULL;
#endif
#ifdef CONFIG_HAS_PLIC
  plic = NULL;
  nr_lines = 0;
#endif
}

bool machine_connect_irqs(const MachineConfig *cfg,
                          const MachineDevice *devices) {
#ifdef CONFIG_HAS_CLINT
  clint = machine_device("clint", NULL);
#endif
#ifdef CONFIG_HAS_PLIC
  plic = machine_device("plic", NULL);
  nr_lines = 0;
  bool used[PLIC_NR_SOURCES] = {0};
#else
  (void)devices;
#endif
  for (int i = 0; i < cfg->nr_node; i++) {
    const MachineNode *node = &cfg->node[i];
    const unsigned source = node->irq;
    if (!source)
      continue;
#ifdef CONFIG_HAS_PLIC
    const MachineDevice *dev = &devices[i];
    if (plic && dev->part->irq_level && source < PLIC_NR_SOURCES) {
      if (used[source]) {
        fprintf(stderr, "%s: PLIC source %u is already connected\n", cfg->name,
                source);
        return false;
      }
      used[source] = true;
      lines[nr_lines].level = dev->part->irq_level;
      lines[nr_lines].ctx = dev->ctx;
      lines[nr_lines].source = source;
      nr_lines++;
      continue;
    }
#endif
    fprintf(stderr, "%s: cannot connect %s to PLIC source %u\n", cfg->name,
            node->id[0] ? node->id : node->type, source);
    return false;
  }
  return true;
}

/* Sample all producers after device ticks and host input, regardless of the
 * PLIC's position in the manifest. A held level can pend again after complete.
 */
void machine_update_irqs(void) {
#ifdef CONFIG_HAS_PLIC
  for (int i = 0; i < nr_lines; i++) {
    if (lines[i].level(lines[i].ctx))
      plic_set_source(plic, lines[i].source);
  }
#endif
}

HartInputs machine_sample_inputs(unsigned hart, uint64_t ticks) {
  (void)hart;
  HartInputs inputs = {.time = ticks / MACHINE_TICKS_PER_MTIME};
#ifdef CONFIG_HAS_CLINT
  if (clint) {
    /* Guest writes to mtime must also be visible to rdtime and Sstc. */
    inputs.time = clint->mtime;
    inputs.msip = clint_msip_level(clint, hart);
    inputs.mtip = clint_mtip_level(clint, hart);
  }
#endif
#ifdef CONFIG_HAS_PLIC
  inputs.meip = plic && plic_irq_level(plic, 2 * hart);
  inputs.seip = plic && plic_irq_level(plic, 2 * hart + 1);
#endif
  return inputs;
}
