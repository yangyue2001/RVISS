/*
 * SPDX-FileCopyrightText: 2026 ECOS Team <ecos-all@ict.ac.cn>
 *
 * SPDX-License-Identifier: MulanPSL-2.0
 */

#ifndef RVISS_RISCV64_PRIV_U_ENCODING_H
#define RVISS_RISCV64_PRIV_U_ENCODING_H

/* fcsr (0x003) = frm << FCSR_FRM_SHIFT | fflags */
#define FCSR_NX (1ull << 0)
#define FCSR_UF (1ull << 1)
#define FCSR_OF (1ull << 2)
#define FCSR_DZ (1ull << 3)
#define FCSR_NV (1ull << 4)
#define FCSR_FFLAGS (FCSR_NX | FCSR_UF | FCSR_OF | FCSR_DZ | FCSR_NV)
#define FCSR_FRM_SHIFT 5
#define FCSR_FRM (7ull << FCSR_FRM_SHIFT)

#endif /* RVISS_RISCV64_PRIV_U_ENCODING_H */
