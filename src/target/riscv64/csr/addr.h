/*
 * SPDX-FileCopyrightText: 2026 ECOS Team <ecos-all@ict.ac.cn>
 *
 * SPDX-License-Identifier: MulanPSL-2.0
 */

#ifndef RVISS_RISCV64_CSR_ADDR_H
#define RVISS_RISCV64_CSR_ADDR_H

/* Fixed numbers are available even when the extension is disabled. */
enum {
#define CSR_ADDR_ONLY
#define CSR(id, number, ...) CSR_##id = number,
#include "all.def"
#undef CSR
#undef CSR_ADDR_ONLY
};

#endif /* RVISS_RISCV64_CSR_ADDR_H */
