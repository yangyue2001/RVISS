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

static void inline take_trap(word_t cause, vaddr_t epc, word_t tval) {
  cpu.pc = riscv_raise_trap(cause, epc, tval);
}

static void retire_counters(void) {
  if ((cpu.csr.mcountinhibit & 1) == 0) cpu.csr.mcycle++;
  if ((cpu.csr.mcountinhibit & 4) == 0) cpu.csr.minstret++;
}

static ExecResult execute_one(vaddr_t pc) {
  const MemResult lo = riscv_ifetch(&cpu, pc, 2);
  if (lo.exception) {
    return exec_trap(lo.cause, lo.tval);
  }

  /* 只有 32 位指令才取第二个半字。原码同时用于译码和非法指令异常。 */
  uint32_t instr = (uint16_t)lo.data;
  const unsigned ilen = (instr & 3) == 3 ? 4 : 2;
  if (ilen == 4) {
    if ((instr & 0x1f) == 0x1f) return exec_trap(EXCP_ILLEGAL_INST, instr);
    const MemResult hi = riscv_ifetch(&cpu, vaddr_add(pc, 2), 2);
    if (hi.exception) return exec_trap(hi.cause, hi.tval);
    instr |= (uint32_t)hi.data << 16;
  }

  Decode decoded;
  if (!riscv_decode(instr, &decoded))
    return exec_trap(EXCP_ILLEGAL_INST, instr);

  ExecContext ctx = {
      .hart = &cpu,
      .pc = pc,
      .next_pc = vaddr_add(pc, ilen),
      .raw_instr = instr,
  };
  const ExecResult result = decoded.exec(&ctx, &decoded.operands);
  if (!result.exception) {
    cpu.pc = ctx.next_pc;
    retire_counters();
  }
  return result;
}

ExecResult riscv_execute(void) {
  const vaddr_t pc = cpu.pc;
  const ExecResult result = execute_one(pc);
  if (result.exception) take_trap(result.cause, pc, result.tval);
  return result;
}

word_t riscv_take_pending_interrupt(void) {
  const word_t cause = riscv_query_intr();
  if (cause == 0) return 0;
  take_trap(cause, cpu.pc, 0);
  return cause;
}

void riscv_step(void) {
  if (cpu.wfi_sleep) {
    if (!riscv_wait_resume()) return;
    /* 单项使能的中断可以唤醒 WFI，全局使能和委托决定是否进入陷阱。 */
    cpu.wfi_sleep = false;
    if (riscv_take_pending_interrupt()) return;
  }
  riscv_execute();
  riscv_take_pending_interrupt();
}
