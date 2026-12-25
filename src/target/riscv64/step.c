/*
 * SPDX-FileCopyrightText: 2026 ECOS Team <ecos-all@ict.ac.cn>
 *
 * SPDX-License-Identifier: MulanPSL-2.0
 */

#include "csr/counters.h"
#include "decode.h"
#include "fetch.h"
#include "trap.h"
#include <cpu/cpu.h>
#include <cpu/step.h>
#include <string.h>

typedef struct {
  FetchedInstr instr;
  Decode decoded;
} Instruction;

/* Only static instruction information is reusable. Registers, permissions
 * checked by the handler and the execution context are live on every step. */
static TrapResult fetch_decode(CpuState *hart, vaddr_t pc, Instruction *out) {
#ifdef CONFIG_RV_INSN_CACHE
  RiscvInsnCache *cache = &hart->runtime.insns;
  const size_t index = (vaddr_bits(pc) >> 1) % ARRLEN(cache->entries);
  RiscvInsnEntry *slot = &cache->entries[index];
  _Static_assert(sizeof(*out) <= sizeof(slot->payload),
                 "instruction cache payload too small");
  if (slot->generation == cache->generation && vaddr_equal(slot->pc, pc) &&
      slot->priv == hart->arch.priv) {
    memcpy(out, slot->payload, sizeof(*out));
    return trap_none();
  }
#endif

  const TrapResult fetch = riscv_fetch(hart, pc, &out->instr);
  if (fetch.exception)
    return fetch;
  if (!riscv_decode(out->instr.raw, &out->decoded))
    return trap_exception(EXCP_ILLEGAL_INST, out->instr.raw);

#ifdef CONFIG_RV_INSN_CACHE
  if (out->instr.cacheable) {
    slot->pc = pc;
    slot->priv = hart->arch.priv;
    slot->generation = cache->generation;
    memcpy(slot->payload, out, sizeof(*out));
  }
#endif
  return trap_none();
}

static bool take_interrupt(CpuState *hart) {
  const word_t pending = riscv_pending_intr(hart);
  if (!pending)
    return false;

  /* Individual enables wake WFI even when trap entry is masked. */
  hart->wfi_sleep = false;
  const word_t cause = riscv_query_intr(&hart->arch, pending);
  if (!cause)
    return false;
  hart->arch.pc = riscv_raise_trap(&hart->arch, cause, hart->arch.pc, 0);
  return true;
}

static StepResult take_exception(CpuArchState *arch, vaddr_t pc,
                                 TrapResult trap) {
  arch->pc = riscv_raise_trap(arch, trap.cause, pc, trap.tval);
  return (StepResult){.event = STEP_EXCEPTION};
}

StepResult riscv_step(CpuState *hart) {
  Assert(hart != NULL, "riscv_step: missing hart");
  if (take_interrupt(hart))
    return (StepResult){.event = STEP_INTERRUPT};
  if (hart->wfi_sleep)
    return (StepResult){.event = STEP_WAITING};

  CpuArchState *arch = &hart->arch;
  const vaddr_t pc = arch->pc;
  Instruction op;
  const TrapResult fetch = fetch_decode(hart, pc, &op);
  if (fetch.exception)
    return take_exception(arch, pc, fetch);

  ExecContext ctx = {
      .hart = hart,
      .pc = pc,
      .next_pc = vaddr_add(pc, op.instr.length),
      .raw_instr = op.instr.raw,
      .count_mask = csr_counter_mask(hart),
  };
  const TrapResult result = op.decoded.exec(&ctx, &op.decoded.operands);
  if (result.exception)
    return take_exception(arch, pc, result);

  arch->pc = ctx.next_pc;
  csr_retire_counters(&arch->csr, ctx.count_mask);
  return (StepResult){.event = STEP_RETIRED};
}
