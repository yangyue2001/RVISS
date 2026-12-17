/*
 * SPDX-FileCopyrightText: 2026 ECOS Team <ecos-all@ict.ac.cn>
 *
 * SPDX-License-Identifier: MulanPSL-2.0
 */

#ifndef RVISS_MACHINE_MACHINE_H
#define RVISS_MACHINE_MACHINE_H

#include <common.h>
#include <cpu/step.h>
#include <machine/run.h>
#include <memory/region.h>

/*
 * The board defines the memory map, device list and reset address.
 * Parts register mappings and optional tick callbacks. The manifest
 * sets instance counts and order. machine_init resets the CPU, maps
 * devices and wires IRQs. Simulator reset and image loading are separate.
 */

#define MACHINE_HART_MAX 1
#define MACHINE_NODE_MAX 16
#define MACHINE_PART_MAX 16

/* Each step takes one tick, even in WFI. Frequency converts ticks to simulated
 * time. */
#define MACHINE_DEFAULT_TIMEBASE_HZ 10000000
#define MACHINE_DEFAULT_UART_HZ 3686400
#define MACHINE_TICKS_PER_MTIME 128
uint64_t machine_tick_hz(void);

typedef struct {
  char type[32];
  char id[32]; /* Empty for anonymous instances */
  paddr_t base;
  unsigned irq;       /* PLIC source, or 0 if disconnected */
  uint32_t clock_hz;  /* 16550 input clock */
  unsigned reg_shift; /* Log2 of 16550 register spacing in bytes */
} MachineNode;

typedef struct MachineConfig {
  char name[64];
  char console[32]; /* UART ID; defaults to the first UART */

  paddr_t ram_base;
  size_t ram_size;
  vaddr_t reset_pc;
  unsigned hart_count;
  uint32_t timebase_hz;

  MachineNode node[MACHINE_NODE_MAX];
  int nr_node;
} MachineConfig;

/*
 * One per device type. The manifest numbers instances of each type from zero.
 */
typedef struct BoardPart {
  const char *type;
  size_t mmio_size;
  unsigned max_instances;
  MemObject (*init)(const MachineNode *node, unsigned index);
  bool (*irq_level)(unsigned index); /* Optional PLIC input level */
  void (*tick)(
      unsigned index); /* Optional; once per mapped instance per step */
} BoardPart;

typedef struct {
  const BoardPart *part;
  unsigned index;
  void *ctx;
} MachineDevice;

/* Device modules register at load time. The type matches the board manifest. */
void machine_add_part(const BoardPart *part);

/* Reset the CPU, map devices and wire interrupts without resetting the
 * simulator. */
bool machine_init(const MachineConfig *cfg);
void machine_shutdown(void);
const CpuState *machine_hart(unsigned index);
const MachineConfig *machine_config(void);
/* Return totals since machine_init by value for comparison across runs. */
MachineStats machine_stats(void);

/* Stop after the current operation. Only machine_init clears shutdown. */
void machine_request_halt(void);
bool machine_halted(void);

/* Look up a mapped instance by type and ID. NULL selects the first of that
 * type. */
void *machine_device(const char *type, const char *id);

/* Resolve sources after mapping. Sample levels before interrupt arbitration. */
bool machine_connect_irqs(const MachineConfig *cfg,
                          const MachineDevice *devices);
HartInputs machine_sample_inputs(unsigned hart);

struct Uart16550;
struct Uart16550 *machine_console_uart(void);

/* Advance devices, allow host input, then sample signals and step the hart. */
/* Halt freezes time. A shutdown during tick also returns false and skips the
 * hart. */
bool machine_advance_time(void);
StepResult machine_step_hart(void);

#endif /* RVISS_MACHINE_MACHINE_H */
