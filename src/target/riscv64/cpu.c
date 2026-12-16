/*
 * SPDX-FileCopyrightText: 2026 ECOS Team <ecos-all@ict.ac.cn>
 *
 * SPDX-License-Identifier: MulanPSL-2.0
 */

#include <common.h>
#include <cpu/cpu.h>
#include <cpu/decode.h>
#include <autoconf.h>
#include <util/log.h>

#include "csr.h"

/* 体系结构状态实例 */
CpuState cpu;

void cpu_reset(vaddr_t reset_pc) {
  memset(&cpu, 0, sizeof(cpu));
  cpu.pc = reset_pc;
  cpu.priv = PRV_M; /* RISC-V 复位后进入 M 模式 */
  csr_init(&cpu);
  riscv_decode_init();
#ifdef CONFIG_RV_PMP
  cpu.pmp_count = CPU_PMP_ENTRIES;
#endif
  Log("cpu reset: pc = " FMT_VADDR ", priv = M", vaddr_bits(reset_pc));
}

const char* cpu_priv_name(Priv priv) {
  switch (priv) {
    case PRV_U:
      return "U";
    case PRV_S:
      return "S";
    case PRV_M:
      return "M";
    default:
      return "?";
  }
}
