/*
 * SPDX-FileCopyrightText: 2026 ECOS Team <ecos-all@ict.ac.cn>
 *
 * SPDX-License-Identifier: MulanPSL-2.0
 */

#ifndef RVISS_CPU_CPU_H
#define RVISS_CPU_CPU_H

#include <common.h>
#include <cpu/csr_state.h>

/* 板级在每个 hart 步开始时采样。SEIP 电平与软件写入的位分开保存。 */
typedef struct {
  uint64_t time;
  bool msip;
  bool mtip;
  bool meip;
  bool seip;
} HartInputs;

/* 特权级编码与 mstatus.MPP 一致：U=0, S=1, M=3 */
typedef enum { PRV_U = 0, PRV_S = 1, PRV_M = 3 } Priv;

typedef struct {
  reg_t gpr[32];
  freg_t fpr[32];
  vaddr_t pc;
  Priv priv;
  CSR csr;

  HartInputs inputs;
  vaddr_t reservation_addr;
  uint8_t reservation_len;
  bool reservation_valid;
  /* WFI 退休后为真。单独使能的中断到来前不再执行指令。 */
  bool wfi_sleep;
  /* 本 hart 实现的 PMP 条目数量。 */
  uint8_t pmp_count;
} CpuState;

/* 构建时确定的能力，与当前 hart 的 satp、counteren 等状态无关。 */
typedef struct {
  unsigned max_paging_bits; /* 仅支持 Bare 时为 0 */
  bool zicntr;
} CpuFeatures;

/* 实现于 src/target/riscv64/cpu.c */
CpuFeatures cpu_features(void);
void cpu_reset(CpuState* hart, vaddr_t reset_pc);
const char* cpu_priv_name(Priv priv);

#endif /* RVISS_CPU_CPU_H */
