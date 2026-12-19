/*
 * SPDX-FileCopyrightText: 2026 ECOS Team <ecos-all@ict.ac.cn>
 *
 * SPDX-License-Identifier: MulanPSL-2.0
 */

#ifndef RVISS_RISCV64_INSTR_EXEC_H
#define RVISS_RISCV64_INSTR_EXEC_H

#include "exec_types.h"    // IWYU pragma: export
#include "operand_types.h" // IWYU pragma: export
#include <autoconf.h>

typedef ExecResult Exec_NONE(ExecContext *);
#define FORMAT(d, type, field)                                                 \
  typedef ExecResult Exec_##d(ExecContext *, const type *);
#include "formats.def"
#undef FORMAT

/* Each implementation declares its own list before defining handlers.
 * The decoder declares all lists together to check shared signatures. */
#define DECLARE_EXEC(n, p, d, e) Exec_##d exec_##e;

#endif /* RVISS_RISCV64_INSTR_EXEC_H */
