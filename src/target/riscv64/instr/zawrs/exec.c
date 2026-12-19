/*
 * SPDX-FileCopyrightText: 2026 ECOS Team <ecos-all@ict.ac.cn>
 *
 * SPDX-License-Identifier: MulanPSL-2.0
 */

#include "instr/exec.h"
#include "csr/priv-m/encoding.h"
#include "trap.h"

#define INSTR DECLARE_EXEC
#include "zawrs.def"
#undef INSTR

/* WRS can resume spuriously. With TW set, use a zero NTO timeout for
 * lower modes. STO always completes and neither form consumes the LR. */
ExecResult exec_wrs_nto(ExecContext *ctx) {
  const CpuState *hart = ctx->hart;
  if (hart->priv != PRV_M && (hart->csr.mstatus & MSTATUS_TW) &&
      hart->reservation.valid && !riscv_wait_resume(hart))
    return exec_trap(EXCP_ILLEGAL_INST, ctx->raw_instr);
  return exec_ok();
}
