/*
 * SPDX-FileCopyrightText: 2026 ECOS Team <ecos-all@ict.ac.cn>
 *
 * SPDX-License-Identifier: MulanPSL-2.0
 */

#include "fetch.h"
#include "access.h"

TrapResult riscv_fetch(const CpuState *hart, vaddr_t pc, FetchedInstr *instr) {
  Assert(hart != NULL && instr != NULL, "riscv_fetch: missing hart or output");
  FetchCursor cursor = {.addr = pc};
  const MemResult low = riscv_ifetch16(hart, &cursor);
  if (low.exception)
    return trap_exception(low.cause, low.tval);

  if ((low.data & 3) != 3) {
    *instr = (FetchedInstr){.raw = low.data, .length = 2};
    return trap_none();
  }

  const MemResult high = riscv_ifetch16(hart, &cursor);
  if (high.exception)
    return trap_exception(high.cause, high.tval);

  /* Fetch faults take priority over an unsupported instruction length.
   * Sstvala reports the first ILEN bits in that case. */
  const uint32_t raw = low.data | (high.data << 16);
  if ((raw & 0x1f) == 0x1f)
    return trap_exception(EXCP_ILLEGAL_INST, raw);
  *instr = (FetchedInstr){.raw = raw, .length = 4};
  return trap_none();
}
