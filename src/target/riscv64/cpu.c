/*
 * SPDX-FileCopyrightText: 2026 ECOS Team <ecos-all@ict.ac.cn>
 *
 * SPDX-License-Identifier: MulanPSL-2.0
 */

#include "csr.h"
#include "decode.h"
#include <common.h>
#include <common/log.h>
#include <cpu/cpu.h>
#include <string.h>

void cpu_reset(CpuState *hart, word_t hart_id, vaddr_t reset_pc) {
  Assert(hart != NULL, "cpu_reset: missing hart");
  riscv_decode_init();

  memset(hart, 0, sizeof(*hart));
  hart->pc = reset_pc;
  hart->priv = PRV_M; /* RISC-V resets into M-mode. */
  csr_init(hart, hart_id);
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
