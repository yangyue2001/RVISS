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

static bool take_interrupt(CpuState *hart) {
  const word_t pending = riscv_pending_intr(hart);
  if (!pending)
    return false;

  /* Individual enables wake WFI even when trap entry is masked. */
  hart->wfi_sleep = false;
  const word_t cause = riscv_query_intr(hart, pending);
  if (!cause)
    return false;
  hart->pc = riscv_raise_trap(hart, cause, hart->pc, 0);
  return true;
}

static StepResult take_exception(CpuState *hart, vaddr_t pc, TrapResult trap) {
  hart->pc = riscv_raise_trap(hart, trap.cause, pc, trap.tval);
  return (StepResult){.event = STEP_EXCEPTION};
}

StepResult riscv_step(CpuState *hart) {
  Assert(hart != NULL, "riscv_step: missing hart");
  if (take_interrupt(hart))
    return (StepResult){.event = STEP_INTERRUPT};
  if (hart->wfi_sleep)
    return (StepResult){.event = STEP_WAITING};

  const vaddr_t pc = hart->pc;
  FetchedInstr instr;
  const TrapResult fetch = riscv_fetch(hart, pc, &instr);
  if (fetch.exception)
    return take_exception(hart, pc, fetch);

  Decode decoded;
  if (!riscv_decode(instr.raw, &decoded))
    return take_exception(hart, pc,
                          trap_exception(EXCP_ILLEGAL_INST, instr.raw));

  ExecContext ctx = {
      .hart = hart,
      .pc = pc,
      .next_pc = vaddr_add(pc, instr.length),
      .raw_instr = instr.raw,
      .count_mask = csr_counter_mask(hart),
  };
  const TrapResult result = decoded.exec(&ctx, &decoded.operands);
  if (result.exception)
    return take_exception(hart, pc, result);

  hart->pc = ctx.next_pc;
  csr_retire_counters(hart, ctx.count_mask);
  return (StepResult){.event = STEP_RETIRED};
}
