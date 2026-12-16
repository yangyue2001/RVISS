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

static void take_pending_interrupt(CpuState* hart, StepResult* step) {
  step->interrupt = riscv_query_intr(hart);
  if (!step->interrupt) return;
  step->interrupt_epc = hart->pc;
  take_trap(hart, step->interrupt, step->interrupt_epc, 0);
  step->next_pc = hart->pc;
}

StepResult riscv_step(CpuState* hart) {
  StepResult step = {.pc = hart->pc, .next_pc = hart->pc};
  if (hart->wfi_sleep) {
    if (!riscv_wait_resume(hart)) {
      step.kind = STEP_WAITING;
      return step;
    }
    /* 单项使能的中断可以唤醒 WFI，全局使能和委托决定是否进入陷阱。 */
    hart->wfi_sleep = false;
    take_pending_interrupt(hart, &step);
    if (step.interrupt) {
      step.kind = STEP_INTERRUPT_ONLY;
      return step;
    }
  }

  const ExecResult result = execute_one(hart, step.pc);
  if (result.exception) {
    step.kind = STEP_EXCEPTION;
    step.cause = result.cause;
    step.tval = result.tval;
    take_trap(hart, result.cause, step.pc, result.tval);
  } else {
    step.kind = STEP_RETIRED;
  }
  step.next_pc = hart->pc;
  take_pending_interrupt(hart, &step);
  return step;
}
