/*
 * SPDX-FileCopyrightText: 2026 ECOS Team <ecos-all@ict.ac.cn>
 *
 * SPDX-License-Identifier: MulanPSL-2.0
 */

#ifndef RVISS_DEVICE_INTC_PLIC_H
#define RVISS_DEVICE_INTC_PLIC_H

#include <memory/region.h>

/*
 * plic_init resets the board's PLIC and returns its MMIO interface.
 * The board samples context 0 for MEIP and context 1 for SEIP.
 */

#define PLIC_NR_SOURCES 32 /* ID 0 is reserved; sources 1..31 */
#define PLIC_MMIO_SIZE UINT64_C(0x4000000)
#define PLIC_NR_CONTEXTS 2

typedef struct Plic {
  uint32_t priority[PLIC_NR_SOURCES];
  uint32_t enable_bits[PLIC_NR_CONTEXTS];
  uint32_t threshold[PLIC_NR_CONTEXTS];
  uint32_t pending;
  uint32_t busy;
} Plic;

MemObject plic_init(Plic *plic);
/* Read the context's output level without claiming an interrupt. */
bool plic_irq_level(const Plic *plic, unsigned context);
/* Call each tick while high. A source can pend again after completion. */
void plic_set_source(Plic *plic, unsigned source);

#endif /* RVISS_DEVICE_INTC_PLIC_H */
