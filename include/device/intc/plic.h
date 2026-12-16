/*
 * SPDX-FileCopyrightText: 2026 ECOS Team <ecos-all@ict.ac.cn>
 *
 * SPDX-License-Identifier: MulanPSL-2.0
 */

#ifndef RVISS_DEVICE_INTC_PLIC_H
#define RVISS_DEVICE_INTC_PLIC_H

#include <memory/region.h>

/*
 * 板卡提供 PLIC 实例，plic_init 复位并返回 MMIO 接口。
 * 板级读取 context 0 的机器外部中断和 context 1 的监管者外部中断。
 */

#define PLIC_NR_SOURCES 32 /* ID 0 保留；source 1..31 */
#define PLIC_MMIO_SIZE UINT64_C(0x4000000)
#define PLIC_NR_CONTEXTS 2

typedef struct Plic {
  uint32_t priority[PLIC_NR_SOURCES];
  uint32_t enable_bits[PLIC_NR_CONTEXTS];
  uint32_t threshold[PLIC_NR_CONTEXTS];
  uint32_t pending;
  uint32_t busy;
} Plic;

MemObject plic_init(Plic* plic);
/* 只读 context 输出电平，不执行 claim。 */
bool plic_irq_level(const Plic* plic, unsigned context);
/* 源电平为高时每步调用，直到 claim/complete 后才能再次挂起。 */
void plic_set_source(Plic* plic, unsigned source);

#endif /* RVISS_DEVICE_INTC_PLIC_H */
