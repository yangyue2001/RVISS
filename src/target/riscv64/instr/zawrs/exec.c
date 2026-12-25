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
TrapResult exec_wrs_nto(ExecContext *ctx) {
  const CpuState *hart = ctx->hart;
  if (hart->arch.priv != PRV_M && (hart->arch.csr.mstatus & MSTATUS_TW) &&
      hart->arch.reservation.valid && !riscv_pending_intr(hart))
    return trap_exception(EXCP_ILLEGAL_INST, ctx->raw_instr);
  return trap_none();
}
