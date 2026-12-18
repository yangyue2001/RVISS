/*
 * SPDX-FileCopyrightText: 2026 ECOS Team <ecos-all@ict.ac.cn>
 *
 * SPDX-License-Identifier: MulanPSL-2.0
 */

#include "instr/exec.h"

#define INSTR DECLARE_EXEC
#include "zifencei.def"
#undef INSTR

ExecResult exec_fence_i(ExecContext *ctx) {
  (void)ctx;
  return exec_ok();
}
