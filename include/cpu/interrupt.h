/*
 * SPDX-FileCopyrightText: 2026 ECOS Team <ecos-all@ict.ac.cn>
 *
 * SPDX-License-Identifier: MulanPSL-2.0
 */

#ifndef RVISS_CPU_INTERRUPT_H
#define RVISS_CPU_INTERRUPT_H

#include <common.h>
#include <cpu/cpu.h>

/* CSR 读、中断仲裁和 WFI 共用的挂起位。 */
word_t cpu_read_mip(const CpuState *hart);

#endif /* RVISS_CPU_INTERRUPT_H */
