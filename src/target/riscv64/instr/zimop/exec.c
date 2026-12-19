/*
 * SPDX-FileCopyrightText: 2026 ECOS Team <ecos-all@ict.ac.cn>
 *
 * SPDX-License-Identifier: MulanPSL-2.0
 */

#include "instr/exec.h"

#define INSTR DECLARE_EXEC
#include "zimop.def"
#undef INSTR

ExecResult exec_mop(ExecContext *ctx, const RdOperands *op) {
  return exec_write_gpr(ctx, op->rd, 0);
}
