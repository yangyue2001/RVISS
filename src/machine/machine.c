/*
 * SPDX-FileCopyrightText: 2026 ECOS Team <ecos-all@ict.ac.cn>
 *
 * SPDX-License-Identifier: MulanPSL-2.0
 */

#include <common.h>
#include <common/log.h>
#include <cpu/cpu.h>
#include <cpu/step.h>
#include <memory/paddr.h>
#include <memory/region.h>

#include "machine.h"

/*
 * The board contains a CPU and the devices in the manifest.
 * Map devices and register tick callbacks before wiring interrupts.
 * Reset the CPU first to preserve IRQs raised during device reset.
 * Simulator reset and image loading are handled elsewhere.
 */

static struct {
  MachineConfig config;
  MachineStats stats;
  bool halted;
  CpuState harts[MACHINE_HART_MAX];
  MachineDevice devices[MACHINE_NODE_MAX];
  struct Uart16550 *console;
} machine;

const MachineConfig *machine_config(void) { return &machine.config; }

MachineStats machine_stats(void) { return machine.stats; }

void machine_request_halt(void) { machine.halted = true; }

bool machine_halted(void) { return machine.halted; }

uint64_t machine_tick_hz(void) {
  return (uint64_t)machine.config.timebase_hz * MACHINE_TICKS_PER_MTIME;
}

struct Uart16550 *machine_console_uart(void) {
  return machine.console;
}

const CpuState *machine_hart(unsigned index) {
  return index < machine.config.hart_count ? &machine.harts[index] : NULL;
}

static struct {
  const BoardPart *part;
  unsigned instances;
} parts[MACHINE_PART_MAX];
static int nr_parts;

/* Tick only devices with callbacks, in manifest order regardless of MMIO
 * layout. */
static struct {
  void (*tick)(unsigned index);
  unsigned index;
} tickers[MACHINE_NODE_MAX];
static int nr_tickers;

static int part_index(const char *name) {
  for (int i = 0; i < nr_parts; i++) {
    if (strcmp(parts[i].part->type, name) == 0)
      return i;
  }
  return -1;
}

void machine_add_part(const BoardPart *part) {
  Assert(part != NULL && part->type != NULL && part->init != NULL &&
             part->mmio_size,
         "incomplete board component");
  Assert(part_index(part->type) < 0, "device %s already registered",
         part->type);
  Assert(nr_parts < MACHINE_PART_MAX, "board component limit exceeded (%d)",
         MACHINE_PART_MAX);
  parts[nr_parts].part = part;
  nr_parts++;
}

void *machine_device(const char *type, const char *id) {
  for (int i = 0; i < machine.config.nr_node; i++) {
    const MachineNode *node = &machine.config.node[i];
    if (strcmp(node->type, type) == 0 && (!id || strcmp(node->id, id) == 0))
      return machine.devices[i].ctx;
  }
  return NULL;
}

static bool machine_register(const MachineConfig *cfg) {
  Assert(cfg->nr_node >= 0 && cfg->nr_node <= MACHINE_NODE_MAX,
         "invalid device count");
  if (!mem_init(cfg->ram_base, cfg->ram_size) ||
      !mem_install_ram(cfg->ram_base, cfg->ram_size)) {
    fprintf(stderr, "%s: failed to initialize RAM\n", cfg->name);
    return false;
  }

  nr_tickers = 0;
  for (int i = 0; i < nr_parts; i++)
    parts[i].instances = 0;

  /* Map devices in manifest order, independent of link order. */
  for (int i = 0; i < cfg->nr_node; i++) {
    const MachineNode *node = &cfg->node[i];
    const char *name = node->type;
    for (int j = 0; j < i; j++) {
      if (node->id[0] && strcmp(node->id, cfg->node[j].id) == 0) {
        fprintf(stderr, "%s: duplicate device id %s\n", cfg->name, node->id);
        return false;
      }
    }
    const int p = part_index(name);
    if (p < 0) {
      fprintf(stderr, "%s: device %s is unavailable in this build\n", cfg->name,
              name);
      return false;
    }
    const BoardPart *part = parts[p].part;
    const unsigned index = parts[p].instances;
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
    machine.devices[i] =
        (MachineDevice){.part = part, .index = index, .ctx = object.ctx};
    parts[p].instances++;
    if (part->tick) {
      tickers[nr_tickers].tick = part->tick;
      tickers[nr_tickers].index = index;
      nr_tickers++;
    }
  }
  return true;
}

bool machine_init(const MachineConfig *cfg) {
  if (cfg->hart_count != 1) {
    fprintf(stderr, "%s: only one hart is supported, got %u\n", cfg->name,
            cfg->hart_count);
    return false;
  }
  machine.config = *cfg;
  machine.stats = (MachineStats){0};
  machine.halted = false;
  if (!machine.config.timebase_hz)
    machine.config.timebase_hz = MACHINE_DEFAULT_TIMEBASE_HZ;
  /* Clear old mappings before remapping the same RAM. */
  mem_region_reset();
  Log("machine: %s", cfg->name);
  for (unsigned i = 0; i < cfg->hart_count; i++) {
    cpu_reset(&machine.harts[i], cfg->reset_pc);
    machine.harts[i].csr.mhartid = i;
  }
  if (!machine_register(&machine.config))
    return false;
  const char *id = cfg->console[0] ? cfg->console : NULL;
  machine.console = machine_device("uart16550", id);
  if (id && !machine.console) {
    fprintf(stderr, "%s: console UART %s not found\n", cfg->name, id);
    return false;
  }
  return machine_connect_irqs(&machine.config, machine.devices);
}

void machine_shutdown(void) {
  mem_region_reset();
  mem_shutdown();
  nr_tickers = 0;
  memset(&machine, 0, sizeof(machine));
}

bool machine_advance_time(void) {
  if (machine.halted)
    return false;
  machine.stats.ticks++;
  for (int i = 0; i < nr_tickers; i++)
    tickers[i].tick(tickers[i].index);
  return !machine.halted;
}

StepResult machine_step_hart(void) {
  CpuState *hart = &machine.harts[0];
  hart->inputs = machine_sample_inputs(0);
  const StepResult step = riscv_step(hart);
  if (step == STEP_RETIRED)
    machine.stats.retired++;
  return step;
}
