/*
 * SPDX-FileCopyrightText: 2026 ECOS Team <ecos-all@ict.ac.cn>
 *
 * SPDX-License-Identifier: MulanPSL-2.0
 */

#include <cpu/cpu.h>
#include <cpu/decode.h>
#include <cpu/step.h>
#include "access.h"

#include "trap.h"

static inline void take_trap(CpuState* hart, word_t cause, vaddr_t epc,
                             word_t tval) {
  hart->pc = riscv_raise_trap(hart, cause, epc, tval);
}

static void retire_counters(CpuState* hart) {
  if ((hart->csr.mcountinhibit & 1) == 0) hart->csr.mcycle++;
  if ((hart->csr.mcountinhibit & 4) == 0) hart->csr.minstret++;
}

static ExecResult execute_one(CpuState* hart, vaddr_t pc) {
  const MemResult lo = riscv_ifetch(hart, pc, 2);
  if (lo.exception) {
    return exec_trap(lo.cause, lo.tval);
  }

  /* 只有 32 位指令才取第二个半字。原码同时用于译码和非法指令异常。 */
  uint32_t instr = (uint16_t)lo.data;
  const unsigned ilen = (instr & 3) == 3 ? 4 : 2;
  if (ilen == 4) {
    if ((instr & 0x1f) == 0x1f) return exec_trap(EXCP_ILLEGAL_INST, instr);
    const MemResult hi = riscv_ifetch(hart, vaddr_add(pc, 2), 2);
    if (hi.exception) return exec_trap(hi.cause, hi.tval);
    instr |= (uint32_t)hi.data << 16;
  }

  Decode decoded;
  if (!riscv_decode(instr, &decoded))
    return exec_trap(EXCP_ILLEGAL_INST, instr);

  ExecContext ctx = {
      .hart = hart,
      .pc = pc,
      .next_pc = vaddr_add(pc, ilen),
      .raw_instr = instr,
  };
  const ExecResult result = decoded.exec(&ctx, &decoded.operands);
  if (!result.exception) {
    hart->pc = ctx.next_pc;
    retire_counters(hart);
  }
  return result;
}

static ExecResult riscv_execute(CpuState* hart) {
  const vaddr_t pc = hart->pc;
  const ExecResult result = execute_one(hart, pc);
  if (result.exception) take_trap(hart, result.cause, pc, result.tval);
  return result;
}

static word_t riscv_take_pending_interrupt(CpuState* hart) {
  const word_t cause = riscv_query_intr(hart);
  if (cause == 0) return 0;
  take_trap(hart, cause, hart->pc, 0);
  return cause;
}

StepResult riscv_step(CpuState* hart) {
  if (hart->wfi_sleep) {
    if (!riscv_wait_resume(hart)) return (StepResult){.kind = STEP_WAITING};
    /* 单项使能的中断可以唤醒 WFI，全局使能和委托决定是否进入陷阱。 */
    hart->wfi_sleep = false;
    const word_t cause = riscv_take_pending_interrupt(hart);
    if (cause)
      return (StepResult){.kind = STEP_INTERRUPT_ONLY, .interrupt = cause};
  }
  const ExecResult result = riscv_execute(hart);
  return (StepResult){
      .kind = result.exception ? STEP_EXCEPTION : STEP_RETIRED,
      .interrupt = riscv_take_pending_interrupt(hart),
  };
}
