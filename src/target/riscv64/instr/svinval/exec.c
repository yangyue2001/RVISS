/*
 * SPDX-FileCopyrightText: 2026 ECOS Team <ecos-all@ict.ac.cn>
 *
 * SPDX-License-Identifier: MulanPSL-2.0
 */

#include "instr/exec.h"

#define INSTR DECLARE_EXEC
#include "svinval.def"
#undef INSTR

/* Memory accesses run in order. Svinval ordering instructions only check
 * privilege. */
TrapResult exec_svinval_order(ExecContext *ctx) {
  if (ctx->hart->arch.priv < PRV_S)
    return trap_exception(EXCP_ILLEGAL_INST, ctx->raw_instr);
  return trap_none();
}
