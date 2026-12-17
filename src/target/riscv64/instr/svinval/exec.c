/*
 * SPDX-FileCopyrightText: 2026 ECOS Team <ecos-all@ict.ac.cn>
 *
 * SPDX-License-Identifier: MulanPSL-2.0
 */

#include "instr/exec.h"

/* 解释器按程序顺序访问内存。Svinval 的两个排序指令只检查特权级。 */
ExecResult exec_sfence_w_inval(ExecContext *ctx) {
  if (ctx->hart->priv < PRV_S)
    return exec_trap(EXCP_ILLEGAL_INST, ctx->raw_instr);
  return exec_ok();
}

ExecResult exec_sinval_vma(ExecContext *ctx) { return exec_sfence_vma(ctx); }

ExecResult exec_sfence_inval_ir(ExecContext *ctx) {
  return exec_sfence_w_inval(ctx);
}
