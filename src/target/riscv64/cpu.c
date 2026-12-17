/*
 * SPDX-FileCopyrightText: 2026 ECOS Team <ecos-all@ict.ac.cn>
 *
 * SPDX-License-Identifier: MulanPSL-2.0
 */

#include <common.h>
#include <cpu/cpu.h>
#include <cpu/decode.h>
#include <autoconf.h>
#include <common/log.h>

#include "csr.h"
#include "mmu.h"

CpuFeatures cpu_features(void) {
  CpuFeatures features = {0};
#ifdef CONFIG_RV_ZICNTR
  features.zicntr = true;
#endif
  if (satp_paging_levels(SATP64_MODE_SV48) > 0)
    features.max_paging_bits = RISCV_SV48_VA_BITS;
  else if (satp_paging_levels(SATP64_MODE_SV39) > 0)
    features.max_paging_bits = RISCV_SV39_VA_BITS;
  return features;
}

void cpu_reset(CpuState* hart, vaddr_t reset_pc) {
  memset(hart, 0, sizeof(*hart));
  hart->pc = reset_pc;
  hart->priv = PRV_M; /* RISC-V 复位后进入 M 模式 */
  csr_init(hart);
  riscv_decode_init();
#ifdef CONFIG_RV_PMP
  hart->pmp_count = CPU_PMP_ENTRIES;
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
