/*
 * SPDX-FileCopyrightText: 2026 ECOS Team <ecos-all@ict.ac.cn>
 *
 * SPDX-License-Identifier: MulanPSL-2.0
 */

#include "cache.h"
#include "csr.h"
#include "csr/counters.h"
#include "decode.h"
#include "pmp.h"
#include <common.h>
#include <common/log.h>
#include <cpu/cpu.h>
#include <string.h>

#ifdef CONFIG_RV_INSN_CACHE
void riscv_flush_instructions(CpuState *hart) {
  RiscvInsnCache *cache = &hart->runtime.insns;
  if (++cache->generation == 0) {
    /* Never reuse a generation while its old entries can still match. */
    memset(cache->entries, 0, sizeof(cache->entries));
    cache->generation = 1;
  }
}
#endif

#ifdef CONFIG_RV_SOFT_TLB
void riscv_flush_translations(CpuState *hart) {
  RiscvTlbState *tlb = &hart->runtime.tlb;
  if (++tlb->generation == 0) {
    memset(tlb, 0, sizeof(*tlb));
    tlb->generation = 1;
  }
  riscv_flush_instructions(hart);
}
#endif

void cpu_reset(CpuState *hart, word_t hart_id, vaddr_t reset_pc) {
  Assert(hart != NULL, "cpu_reset: missing hart");
  riscv_decode_init();

  memset(hart, 0, sizeof(*hart));
  riscv_flush_translations(hart);
  hart->arch.pc = reset_pc;
  hart->arch.priv = PRV_M; /* RISC-V resets into M-mode. */
  csr_init(&hart->arch.csr, hart_id);
  Log("cpu reset: pc = " FMT_VADDR ", priv = M", vaddr_bits(reset_pc));
}

void cpu_rebuild_runtime(CpuState *hart) {
  Assert(hart != NULL, "cpu_rebuild_runtime: missing hart");
#ifdef CONFIG_RV_PMP
  riscv_pmp_rebuild(&hart->arch.csr.pmp, &hart->runtime.pmp);
#endif
#ifdef CONFIG_RV_ZIHPM
  csr_rebuild_hpm(hart);
#endif
  riscv_flush_translations(hart);
}

const char *cpu_priv_name(Priv priv) {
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
