/*
 * SPDX-FileCopyrightText: 2026 ECOS Team <ecos-all@ict.ac.cn>
 *
 * SPDX-License-Identifier: MulanPSL-2.0
 */

#include "decode.h"
#include <autoconf.h>
#include <common.h>
#include <common/log.h>
#include <cpu/cpu.h>
#include <string.h>

#include "csr.h"
#include "mmu.h"
#include "mmu/encoding.h"

/* Multi-letter ISA names for discovery. Privilege and firmware controls
 * still apply to individual accesses. Report B through its three subsets. */
static const char *const extensions[] = {
#ifdef CONFIG_RV_ZICBOM
    "zicbom",
#endif
#ifdef CONFIG_RV_ZICBOP
    "zicbop",
#endif
#ifdef CONFIG_RV_ZICBOZ
    "zicboz",
#endif
#ifdef CONFIG_RV_ZICNTR
    "zicntr",
#endif
#ifdef CONFIG_RV_ZICOND
    "zicond",
#endif
    "zicsr",       "zifencei",
#ifdef CONFIG_RV_ZIHINTNTL
    "zihintntl",
#endif
#ifdef CONFIG_RV_ZIHINTPAUSE
    "zihintpause",
#endif
#ifdef CONFIG_RV_ZIHPM
    "zihpm",
#endif
#ifdef CONFIG_RV_ZIMOP
    "zimop",
#endif
#ifdef CONFIG_RV_ZACAS
    "zacas",
#endif
#ifdef CONFIG_RV_ZAWRS
    "zawrs",
#endif
#ifdef CONFIG_RV_ZBA
    "zba",
#endif
#ifdef CONFIG_RV_ZBB
    "zbb",
#endif
#ifdef CONFIG_RV_ZBC
    "zbc",
#endif
#ifdef CONFIG_RV_ZBKB
    "zbkb",
#endif
#ifdef CONFIG_RV_ZBS
    "zbs",
#endif
#ifdef CONFIG_RV_ZCB
    "zcb",
#endif
#ifdef CONFIG_RV_ZCMOP
    "zcmop",
#endif
#ifdef CONFIG_RV_ZFA
    "zfa",
#endif
#ifdef CONFIG_RV_SSCOFPMF
    "sscofpmf",
#endif
#ifdef CONFIG_RV_SSTC
    "sstc",
#endif
#ifdef CONFIG_RV_SVINVAL
    "svinval",
#endif
#ifdef CONFIG_RV_SVNAPOT
    "svnapot",
#endif
#ifdef CONFIG_RV_SVPBMT
    "svpbmt",
#endif
};

CpuFeatures cpu_features(void) {
  CpuFeatures features = {
      .extensions = extensions,
      .extension_count = ARRLEN(extensions),
  };
#ifdef CONFIG_RV_ZICNTR
  features.zicntr = true;
#endif
  if (satp_paging_levels(SATP64_MODE_SV48) > 0)
    features.max_paging_bits = RISCV_SV48_VA_BITS;
  else if (satp_paging_levels(SATP64_MODE_SV39) > 0)
    features.max_paging_bits = RISCV_SV39_VA_BITS;
  return features;
}

void cpu_reset(CpuState *hart, vaddr_t reset_pc) {
  Assert(hart != NULL, "cpu_reset: missing hart");
  riscv_decode_init();

  memset(hart, 0, sizeof(*hart));
  hart->pc = reset_pc;
  hart->priv = PRV_M; /* RISC-V resets into M-mode. */
  csr_init(hart);
  Log("cpu reset: pc = " FMT_VADDR ", priv = M", vaddr_bits(reset_pc));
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
