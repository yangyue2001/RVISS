/*
 * SPDX-FileCopyrightText: 2026 ECOS Team <ecos-all@ict.ac.cn>
 *
 * SPDX-License-Identifier: MulanPSL-2.0
 */

#include "csr/counters.h"
#include "decode.h"
#include "fetch.h"
#include <cpu/cpu.h>
#include <cpu/step.h>

#include "trap.h"

static inline void take_trap(CpuState *hart, word_t cause, vaddr_t epc,
                             word_t tval) {
  hart->pc = riscv_raise_trap(hart, cause, epc, tval);
}

static TrapResult execute_one(CpuState *hart, vaddr_t pc) {
  FetchedInstr instr;
  const TrapResult fetch = riscv_fetch(hart, pc, &instr);
  if (fetch.exception)
    return fetch;

  Decode decoded;
  if (!riscv_decode(instr.raw, &decoded))
    return trap_exception(EXCP_ILLEGAL_INST, instr.raw);

  ExecContext ctx = {
      .hart = hart,
      .pc = pc,
      .next_pc = vaddr_add(pc, instr.length),
      .raw_instr = instr.raw,
      .count_mask = csr_counter_mask(hart),
  };
  const TrapResult result = decoded.exec(&ctx, &decoded.operands);
  if (!result.exception) {
    hart->pc = ctx.next_pc;
    csr_retire_counters(hart, ctx.count_mask);
  }
  return result;
}

static bool take_pending_interrupt(CpuState *hart, word_t pending) {
  if (!pending)
    return false;
  const word_t cause = riscv_query_intr(hart, pending);
  if (!cause)
    return false;
  take_trap(hart, cause, hart->pc, 0);
  return true;
}

StepResult riscv_step(CpuState *hart) {
  Assert(hart != NULL, "riscv_step: missing hart");
  if (hart->wfi_sleep) {
    const word_t pending = riscv_pending_intr(hart);
    if (!pending)
      return STEP_WAITING;
    /* Individual enables wake WFI. Global enables and delegation control trap
     * entry. */
    hart->wfi_sleep = false;
    if (take_pending_interrupt(hart, pending))
      return STEP_INTERRUPT_ONLY;
  }

  const vaddr_t pc = hart->pc;
  const TrapResult result = execute_one(hart, pc);
  if (result.exception)
    take_trap(hart, result.cause, pc, result.tval);
  take_pending_interrupt(hart, riscv_pending_intr(hart));
  return result.exception ? STEP_EXCEPTION : STEP_RETIRED;
}
