/*
 * SPDX-FileCopyrightText: 2026 ECOS Team <ecos-all@ict.ac.cn>
 *
 * SPDX-License-Identifier: MulanPSL-2.0
 */

#ifndef RVISS_MACHINE_MACHINE_H
#define RVISS_MACHINE_MACHINE_H

#include <cpu/step.h>
#include <machine/board.h>
#include <machine/stats.h>

/* Reset the CPU, map devices and wire interrupts. Failure leaves no board. */
bool machine_init(const MachineConfig *cfg);
void machine_shutdown(void);
const CpuState *machine_hart(unsigned index);
const MachineConfig *machine_config(void);
/* For image loading only. The full range must map to this board's RAM. */
uint8_t *machine_ram_ptr(paddr_t addr, size_t len);
/* Return totals since machine_init by value for comparison across runs. */
MachineStats machine_stats(void);

/* Stop after the current operation. Only machine_init clears shutdown. */
void machine_request_halt(void);
bool machine_halted(void);

struct Uart16550;
struct Uart16550 *machine_console_uart(void);

/* Advance devices once. On halt, stop before polling or stepping the hart. */
bool machine_advance_time(void);
/* Sample inputs after host I/O, then execute at most one instruction. */
StepResult machine_step_hart(void);
/* Recheck after retirement without advancing time or sampling again. */
bool machine_take_interrupt(void);

#endif /* RVISS_MACHINE_MACHINE_H */
