/*
 * SPDX-FileCopyrightText: 2026 ECOS Team <ecos-all@ict.ac.cn>
 *
 * SPDX-License-Identifier: MulanPSL-2.0
 */

#ifndef RVISS_RISCV64_EXEC_TYPES_H
#define RVISS_RISCV64_EXEC_TYPES_H

#include <common.h>
#include <cpu/cpu.h>
#include <trap.h>

/* Context for one decoded instruction. Helpers may update hart state directly,
 * but stage the next PC here; the execution boundary commits it only on
 * success. A synchronous trap must not leave disallowed architectural writes;
 * any ISA-defined implicit side effects follow that instruction's semantics. */
typedef struct {
  CpuState *hart;
  vaddr_t pc;      /* address of this instruction */
  vaddr_t next_pc; /* sequential by default; committed only after success */
  uint32_t raw_instr;
  uint32_t count_mask; /* Pre-instruction enables, minus explicit writes. */
} ExecContext;

typedef struct {
  bool exception;
  word_t tval;
  Exception cause;
} ExecResult;

static inline void gpr_write(CpuState *hart, uint8_t rd, word_t value) {
  if (rd != 0)
    hart->gpr[rd] = value;
}

static inline word_t gpr_read(CpuState *hart, uint8_t rs) {
  return (rs == 0) ? 0 : hart->gpr[rs];
}

static inline ExecResult exec_ok(void) {
  return (ExecResult){
      .exception = false,
  };
}

static inline ExecResult exec_write_gpr(ExecContext *ctx, uint8_t rd,
                                        word_t value) {
  gpr_write(ctx->hart, rd, value);
  return exec_ok();
}

static inline ExecResult exec_trap(Exception cause, word_t tval) {
  return (ExecResult){
      .exception = true,
      .tval = tval,
      .cause = cause,
  };
}

// Return status with xIE <- xPIE and xPIE <- 1.
static inline uint64_t xret_restore_xie(uint64_t status, uint64_t xie_bit,
                                        uint64_t xpie_bit) {
  const bool pie = (status & xpie_bit) != 0;
  status = pie ? (status | xie_bit) : (status & ~xie_bit);
  return status | xpie_bit;
}

#endif /* RVISS_RISCV64_EXEC_TYPES_H */
