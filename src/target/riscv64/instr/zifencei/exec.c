/*
 * SPDX-FileCopyrightText: 2026 ECOS Team <ecos-all@ict.ac.cn>
 *
 * SPDX-License-Identifier: MulanPSL-2.0
 */

#include "instr/exec.h"

#include "cache.h"

#define INSTR DECLARE_EXEC
#include "zifencei.def"
#undef INSTR

TrapResult exec_fence_i(ExecContext *ctx) {
  riscv_flush_instructions(ctx->hart);
  return trap_none();
}
