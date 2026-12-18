/*
 * SPDX-FileCopyrightText: 2026 ECOS Team <ecos-all@ict.ac.cn>
 *
 * SPDX-License-Identifier: MulanPSL-2.0
 */

#ifndef RVISS_RISCV64_INSTR_EXEC_H
#define RVISS_RISCV64_INSTR_EXEC_H

#include "exec_types.h"
#include "operand_types.h"
#include <autoconf.h>

/* Shared prototypes require compatible signatures for encodings that reuse an
 * exec. */
typedef ExecResult Exec_NONE(ExecContext *);
#define FORMAT(d, type, field)                                                 \
  typedef ExecResult Exec_##d(ExecContext *, const type *);
#include "formats.def"
#undef FORMAT

#define INSTR(n, p, d, e) Exec_##d exec_##e;
#include "all.def"
#undef INSTR

#endif /* RVISS_RISCV64_INSTR_EXEC_H */
