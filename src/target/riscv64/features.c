/*
 * SPDX-FileCopyrightText: 2026 ECOS Team <ecos-all@ict.ac.cn>
 *
 * SPDX-License-Identifier: MulanPSL-2.0
 */

#include "mmu.h"
#include <autoconf.h>
#include <cpu/cpu.h>

static const char *const extensions[] = {
#define EXT(name) #name,
#include "extensions.def"
#undef EXT
};

CpuFeatures cpu_features(void) {
  return (CpuFeatures){
      .max_paging_bits = satp_paging_levels(SATP64_MODE_SV48) > 0
                             ? RISCV_SV48_VA_BITS
                             : RISCV_SV39_VA_BITS,
      .extensions = extensions,
      .extension_count = ARRLEN(extensions),
  };
}
