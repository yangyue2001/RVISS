/*
 * SPDX-FileCopyrightText: 2026 ECOS Team <ecos-all@ict.ac.cn>
 *
 * SPDX-License-Identifier: MulanPSL-2.0
 */

#include "fetch.h"
#include "access.h"

TrapResult riscv_fetch(const CpuState *hart, vaddr_t pc, FetchedInstr *instr) {
  Assert(hart != NULL && instr != NULL, "riscv_fetch: missing hart or output");
  const MemResult read = riscv_ifetch(hart, pc);
  if (read.exception)
    return trap_exception(read.cause, read.tval);

  const uint32_t raw = read.data;
  if (riscv_is_compressed(raw)) {
    *instr = (FetchedInstr){.raw = (uint16_t)raw, .length = 2};
    return trap_none();
  }

  /* Fetch faults take priority over an unsupported instruction length.
   * Sstvala reports the first ILEN bits in that case. */
  if ((raw & 0x1f) == 0x1f)
    return trap_exception(EXCP_ILLEGAL_INST, raw);
  *instr = (FetchedInstr){.raw = raw, .length = 4};
  return trap_none();
}
