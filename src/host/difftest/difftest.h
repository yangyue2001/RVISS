/*
 * SPDX-FileCopyrightText: 2026 ECOS Team <ecos-all@ict.ac.cn>
 *
 * SPDX-License-Identifier: MulanPSL-2.0
 */

#ifndef RVISS_DIFFTEST_H
#define RVISS_DIFFTEST_H

#include "ref.h"
#include <cpu/step.h>
#include <host/host.h>

/* A session spans all debugger commands, including pauses between runs. */
HostResult difftest_init(const RefOps *ops, const ImageLayout *image);
bool difftest_can_step(void);
HostResult difftest_check(StepEvent result);
void difftest_report(void);
void difftest_shutdown(void);

bool dut_ref_config(size_t image_extent, RefConfig *cfg);

RefMmio difftest_mmio_init(void);
bool difftest_mmio_check(void);

RefStore difftest_store_init(const RefConfig *cfg);
bool difftest_store_check(void);

bool compare_state(const CpuState *dut, const ArchState *ref);

#endif
