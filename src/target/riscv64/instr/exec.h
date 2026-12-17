/*
 * SPDX-FileCopyrightText: 2026 ECOS Team <ecos-all@ict.ac.cn>
 *
 * SPDX-License-Identifier: MulanPSL-2.0
 */

#ifndef RVISS_RISCV64_INSTR_EXEC_H
#define RVISS_RISCV64_INSTR_EXEC_H

#include <autoconf.h>
#include <cpu/exec.h>

/* 实现和分派共用原型。若多条编码复用同一 exec，声明也必须相容。 */
typedef ExecResult Exec_NONE(ExecContext *);
#define FORMAT(d, type, field)                                                 \
  typedef ExecResult Exec_##d(ExecContext *, const type *);
#include "formats.def"
#undef FORMAT

#define INSTR(n, p, d, e) Exec_##d exec_##e;
#include "all.def"
#undef INSTR

#endif /* RVISS_RISCV64_INSTR_EXEC_H */
