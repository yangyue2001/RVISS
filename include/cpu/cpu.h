/*
 * SPDX-FileCopyrightText: 2026 ECOS Team <ecos-all@ict.ac.cn>
 *
 * SPDX-License-Identifier: MulanPSL-2.0
 */

#ifndef RVISS_CPU_CPU_H
#define RVISS_CPU_CPU_H

#include <common.h>
#include <cpu/csr_state.h>

/*
 * 体系结构状态。
 *
 * 为什么放在 include/ 而不是 target 私有头里：
 * 引擎需要读写 pc（调用 exec 前推进、跳转指令改写），所以 cpu 是
 * 引擎与 target 共享的数据结构——NEMU 也是这么做的（include/isa.h
 * 里 extern CPU_state cpu）。RVISS 只有 RV64，所以这里不搞 ISA 抽象。
 */

/* 特权级编码与 mstatus.MPP 一致：U=0, S=1, M=3 */
typedef enum { PRV_U = 0, PRV_S = 1, PRV_M = 3 } Priv;

typedef struct {
  reg_t gpr[32];
  freg_t fpr[32];
  vaddr_t pc;
  Priv priv;
  CSR csr;

  /* 板级硬件中断输入（当前电平） */
  bool hw_msip; /* CLINT msip */
  bool hw_mtip; /* CLINT mtime >= mtimecmp */
  bool hw_meip; /* PLIC M context */
  bool hw_seip; /* PLIC S context，与 mip.SEIP 软件位取或 */
  vaddr_t reservation_addr;
  uint8_t reservation_len;
  bool reservation_valid;
  /* WFI 退休后为真。单独使能的中断到来前不再执行指令。 */
  bool wfi_sleep;
  /* 本 hart 实现的 PMP 条目数量。 */
  uint8_t pmp_count;
} CpuState;

extern CpuState cpu;

/* 实现于 src/target/riscv64/cpu.c */
void cpu_reset(vaddr_t reset_pc);
const char* cpu_priv_name(Priv priv);

#endif /* RVISS_CPU_CPU_H */
