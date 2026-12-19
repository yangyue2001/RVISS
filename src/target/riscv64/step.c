/*
 * SPDX-FileCopyrightText: 2026 ECOS Team <ecos-all@ict.ac.cn>
 *
 * SPDX-License-Identifier: MulanPSL-2.0
 */

#include "access.h"
#include "csr/priv-m/encoding.h"
#include <autoconf.h>
#ifdef CONFIG_RV_ZIHPM
#include "csr.h"
#endif
#include "decode.h"
#include <cpu/cpu.h>
#include <cpu/step.h>

#include "trap.h"

static inline void take_trap(CpuState *hart, word_t cause, vaddr_t epc,
                             word_t tval) {
  hart->pc = riscv_raise_trap(hart, cause, epc, tval);
}

static uint32_t counter_mask(const CpuState *hart) {
  uint32_t mask = MCOUNTINHIBIT_CY | MCOUNTINHIBIT_IR;
#ifdef CONFIG_RV_ZIHPM
  mask |= hart->csr.hpm.active[hart->priv];
#endif
  return mask & ~(uint32_t)hart->csr.mcountinhibit;
}

static void retire_counters(CpuState *hart, uint32_t mask) {
  if (mask & MCOUNTINHIBIT_CY)
    hart->csr.mcycle++;
  if (mask & MCOUNTINHIBIT_IR)
    hart->csr.minstret++;
#ifdef CONFIG_RV_ZIHPM
  const uint32_t hpm = mask & ~((1u << CPU_HPM_FIRST) - 1);
  if (hpm)
    csr_count_hpm(hart, hpm);
#endif
}

static ExecResult execute_one(CpuState *hart, vaddr_t pc) {
  const MemResult lo = riscv_ifetch(hart, pc, 2);
  if (lo.exception) {
    return exec_trap(lo.cause, lo.tval);
  }

  /* Sstvala needs min(instruction length, ILEN) bits even for an
   * unsupported length. Fetch faults on the second half take priority. */
  uint32_t instr = (uint16_t)lo.data;
  const unsigned ilen = (instr & 3) == 3 ? 4 : 2;
  if (ilen == 4) {
    const MemResult hi = riscv_ifetch(hart, vaddr_add(pc, 2), 2);
    if (hi.exception)
      return exec_trap(hi.cause, hi.tval);
    instr |= (uint32_t)hi.data << 16;
    if ((instr & 0x1f) == 0x1f)
      return exec_trap(EXCP_ILLEGAL_INST, instr);
  }

  Decode decoded;
  if (!riscv_decode(instr, &decoded))
    return exec_trap(EXCP_ILLEGAL_INST, instr);

  ExecContext ctx = {
      .hart = hart,
      .pc = pc,
      .next_pc = vaddr_add(pc, ilen),
      .raw_instr = instr,
      .count_mask = counter_mask(hart),
  };
  const ExecResult result = decoded.exec(&ctx, &decoded.operands);
  if (!result.exception) {
    hart->pc = ctx.next_pc;
    retire_counters(hart, ctx.count_mask);
  }
  return result;
}

static bool take_pending_interrupt(CpuState *hart) {
  const word_t cause = riscv_query_intr(hart);
  if (!cause)
    return false;
  take_trap(hart, cause, hart->pc, 0);
  return true;
}

StepResult riscv_step(CpuState *hart) {
  Assert(hart != NULL, "riscv_step: missing hart");
  if (hart->wfi_sleep) {
    if (!riscv_wait_resume(hart))
      return STEP_WAITING;
    /* Individual enables wake WFI. Global enables and delegation control trap
     * entry. */
    hart->wfi_sleep = false;
    if (take_pending_interrupt(hart))
      return STEP_INTERRUPT_ONLY;
  }

  const vaddr_t pc = hart->pc;
  const ExecResult result = execute_one(hart, pc);
  if (result.exception)
    take_trap(hart, result.cause, pc, result.tval);
  take_pending_interrupt(hart);
  return result.exception ? STEP_EXCEPTION : STEP_RETIRED;
}
