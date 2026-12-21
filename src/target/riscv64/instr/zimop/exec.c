/*
 * SPDX-FileCopyrightText: 2026 ECOS Team <ecos-all@ict.ac.cn>
 *
 * SPDX-License-Identifier: MulanPSL-2.0
 */

#include "instr/exec.h"

#define INSTR DECLARE_EXEC
#include "zimop.def"
#undef INSTR

TrapResult exec_mop(ExecContext *ctx, const RdOperands *op) {
  gpr_write(ctx->hart, op->rd, 0);
  return trap_none();
}
