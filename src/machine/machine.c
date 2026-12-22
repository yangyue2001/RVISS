/*
 * SPDX-FileCopyrightText: 2026 ECOS Team <ecos-all@ict.ac.cn>
 *
 * SPDX-License-Identifier: MulanPSL-2.0
 */

#include <autoconf.h>
#include <common.h>
#include <common/log.h>
#include <cpu/cpu.h>
#include <cpu/step.h>
#include <machine/machine.h>
#include <memory/paddr.h>
#include <memory/ram.h>
#include <stdio.h>
#include <string.h>

#include "internal.h"

/*
 * The board contains a CPU and the devices in the manifest.
 * Map devices and register tick callbacks before wiring interrupts.
 * Reset the CPU first to preserve IRQs raised during device reset.
 * Simulator reset and image loading are handled elsewhere.
 */

enum { MACHINE_DEFAULT_TIMEBASE_HZ = 10000000 };

static struct {
  MachineConfig config;
  MachineStats stats;
  bool halted;
  CpuState harts[MACHINE_HART_MAX];
  Ram ram;
  MachineDevice devices[MACHINE_NODE_MAX];
  struct Uart16550 *console;
} machine;

const MachineConfig *machine_config(void) { return &machine.config; }

MachineStats machine_stats(void) { return machine.stats; }

void machine_request_halt(void) { machine.halted = true; }

bool machine_halted(void) { return machine.halted; }

struct Uart16550 *machine_console_uart(void) {
  return machine.console;
}

const CpuState *machine_hart(unsigned index) {
  return index < machine.config.hart_count ? &machine.harts[index] : NULL;
}

uint8_t *machine_ram_ptr(paddr_t addr, size_t len) {
  MemTarget target;
  if (!paddr_prepare(addr, len, &target) ||
      target.region->object.ctx != &machine.ram)
    return NULL;
  return machine.ram.data + target.offset;
}

/* Kconfig selects types; the board manifest selects instances and order. */
static const BoardPart *const board_parts[] = {
#ifdef CONFIG_HAS_CLINT
    &clint_part,
#endif
#ifdef CONFIG_HAS_PLIC
    &plic_part,
#endif
#ifdef CONFIG_HAS_UART16550
    &uart16550_part,
#endif
    NULL,
};

/* Tick only devices with callbacks, in manifest order regardless of MMIO
 * layout. */
static struct {
  void (*tick)(void *ctx);
  void *ctx;
} tickers[MACHINE_NODE_MAX];
static int nr_tickers;

static const BoardPart *find_part(const char *type) {
  for (size_t i = 0; board_parts[i]; i++) {
    if (strcmp(board_parts[i]->type, type) == 0)
      return board_parts[i];
  }
  return NULL;
}

void *machine_device(const char *type, const char *id) {
  Assert(type != NULL, "machine_device: missing device type");
  for (int i = 0; i < machine.config.nr_node; i++) {
    const MachineNode *node = &machine.config.node[i];
    if (strcmp(node->type, type) == 0 && (!id || strcmp(node->id, id) == 0))
      return machine.devices[i].ctx;
  }
  return NULL;
}

static void unmap_board(void) {
  nr_tickers = 0;
  machine_disconnect_irqs();
  mem_region_reset();
  ram_destroy(&machine.ram);
}

static bool map_board(const MachineConfig *cfg) {
  Assert(cfg->nr_node >= 0 && cfg->nr_node <= MACHINE_NODE_MAX,
         "invalid device count");
  if (!ram_init(&machine.ram, cfg->ram_size)) {
    fprintf(stderr, "%s: failed to initialize RAM\n", cfg->name);
    return false;
  }
  MemObject ram = ram_object(&machine.ram);
  if (!mem_region_add(cfg->ram_base, machine.ram.size, PMA_MEMORY, &ram)) {
    fprintf(stderr, "%s: cannot map RAM at " FMT_PADDR "\n", cfg->name,
            paddr_bits(cfg->ram_base));
    return false;
  }
  Log("memory: %zu MiB @ " FMT_PADDR, machine.ram.size >> 20,
      paddr_bits(cfg->ram_base));

  for (int i = 0; i < cfg->nr_node; i++) {
    const MachineNode *node = &cfg->node[i];
    const char *name = node->type;
    const BoardPart *part = find_part(name);
    if (!part) {
      fprintf(stderr, "%s: device %s is unavailable in this build\n", cfg->name,
              name);
      return false;
    }
    unsigned index = 0;
    for (int j = 0; j < i; j++) {
      if (node->id[0] && strcmp(node->id, cfg->node[j].id) == 0) {
        fprintf(stderr, "%s: duplicate device id %s\n", cfg->name, node->id);
        return false;
      }
      if (machine.devices[j].part == part)
        index++;
    }
    if (index >= part->max_instances) {
      fprintf(stderr, "%s: %s supports at most %u instances\n", cfg->name, name,
              part->max_instances);
      return false;
    }
    MemObject object = part->init(node, index);
    if (!mem_region_add(node->base, part->mmio_size, PMA_MMIO, &object)) {
      fprintf(stderr, "%s: cannot map %s at " FMT_PADDR "\n", cfg->name, name,
              paddr_bits(node->base));
      return false;
    }
    machine.devices[i] = (MachineDevice){.part = part, .ctx = object.ctx};
    if (part->tick) {
      tickers[nr_tickers].tick = part->tick;
      tickers[nr_tickers].ctx = object.ctx;
      nr_tickers++;
    }
  }
  return true;
}

bool machine_init(const MachineConfig *cfg) {
  Assert(cfg != NULL, "machine_init: missing configuration");
  if (cfg->hart_count != 1) {
    fprintf(stderr, "%s: only one hart is supported, got %u\n", cfg->name,
            cfg->hart_count);
    goto fail;
  }
  if (!vaddr_aligned(cfg->reset_pc, 2)) {
    fprintf(stderr, "%s: reset_pc " FMT_VADDR " must be 2-byte aligned\n",
            cfg->name, vaddr_bits(cfg->reset_pc));
    goto fail;
  }
  machine.config = *cfg;
  machine.stats = (MachineStats){0};
  machine.halted = false;
  if (!machine.config.timebase_hz)
    machine.config.timebase_hz = MACHINE_DEFAULT_TIMEBASE_HZ;
  unmap_board();
  Log("machine: %s", cfg->name);
  for (unsigned i = 0; i < cfg->hart_count; i++)
    cpu_reset(&machine.harts[i], i, cfg->reset_pc);
  if (!map_board(&machine.config))
    goto fail;
  const char *id = cfg->console[0] ? cfg->console : NULL;
  machine.console = machine_device("uart16550", id);
  if (id && !machine.console) {
    fprintf(stderr, "%s: console UART %s not found\n", cfg->name, id);
    goto fail;
  }
  if (!machine_connect_irqs(&machine.config, machine.devices))
    goto fail;
  return true;

fail:
  machine_shutdown();
  return false;
}

void machine_shutdown(void) {
  unmap_board();
  memset(&machine, 0, sizeof(machine));
}

bool machine_advance_time(void) {
  if (machine.halted)
    return false;
  machine.stats.ticks++;
  for (int i = 0; i < nr_tickers; i++)
    tickers[i].tick(tickers[i].ctx);
  return !machine.halted;
}

StepResult machine_step_hart(void) {
  CpuState *hart = &machine.harts[0];
  hart->inputs = machine_sample_inputs(0, machine.stats.ticks);
  const StepResult step = riscv_step(hart);
  if (step.event == STEP_RETIRED)
    machine.stats.retired++;
  return step;
}

bool machine_take_interrupt(void) {
  return riscv_take_interrupt(&machine.harts[0]);
}
