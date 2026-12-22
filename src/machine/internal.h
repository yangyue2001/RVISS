/*
 * SPDX-FileCopyrightText: 2026 ECOS Team <ecos-all@ict.ac.cn>
 *
 * SPDX-License-Identifier: MulanPSL-2.0
 */

#ifndef RVISS_MACHINE_INTERNAL_H
#define RVISS_MACHINE_INTERNAL_H

#include <cpu/inputs.h>
#include <machine/board.h>
#include <memory/region.h>

#define MACHINE_HART_MAX 1

/*
 * Only init needs the per-type index. All runtime callbacks use the same
 * instance as the MMIO callbacks returned by init.
 */
typedef struct BoardPart {
  const char *type;
  size_t mmio_size;
  unsigned max_instances;
  MemObject (*init)(const MachineNode *node, unsigned index);
  bool (*irq_level)(const void *ctx); /* Optional PLIC input level */
  void (*tick)(void *ctx);            /* Optional logical time update */
} BoardPart;

extern const BoardPart clint_part;
extern const BoardPart plic_part;
extern const BoardPart uart16550_part;

typedef struct {
  const BoardPart *part;
  void *ctx;
} MachineDevice;

/* Look up a mapped instance by type and ID. NULL selects the first of that
 * type. */
void *machine_device(const char *type, const char *id);

bool machine_connect_irqs(const MachineConfig *cfg,
                          const MachineDevice *devices);
void machine_disconnect_irqs(void);
/* Latch device requests once per tick, then read the hart's input levels. */
HartInputs machine_sample_inputs(unsigned hart, uint64_t ticks);

#endif /* RVISS_MACHINE_INTERNAL_H */
