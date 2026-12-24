/*
 * SPDX-FileCopyrightText: 2026 ECOS Team <ecos-all@ict.ac.cn>
 *
 * SPDX-License-Identifier: MulanPSL-2.0
 */

#include "difftest.h"
#include <autoconf.h>
#include <machine/machine.h>
#include <stdio.h>

bool dut_ref_config(size_t image_extent, RefConfig *cfg) {
  const MachineConfig *board = machine_config();
  const uint64_t pc = vaddr_bits(board->reset_pc);
  if (pc - paddr_bits(board->ram_base) >= image_extent) {
    fprintf(stderr, "reset PC outside the loaded RAM range\n");
    return false;
  }

  const CpuFeatures cpu = cpu_features();
  *cfg = (RefConfig){
      .base = paddr_bits(board->ram_base),
      .ram_size = board->ram_size,
      .reset_pc = pc,
      .ram = machine_ram_ptr(board->ram_base, board->ram_size),
      .extensions = cpu.extensions,
      .extension_count = cpu.extension_count,
      .paging_bits = cpu.max_paging_bits,
#ifdef CONFIG_RV_PMP
      .pmp_entries = CPU_PMP_ENTRIES,
      .pmp_granularity_bytes = CONFIG_RV_PMP_GRANULARITY,
#endif
#ifdef CONFIG_RV_MISALIGNED_NATIVE
      .misaligned = true,
#endif
  };
  return cfg->ram != NULL;
}
