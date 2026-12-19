/*
 * SPDX-FileCopyrightText: 2026 ECOS Team <ecos-all@ict.ac.cn>
 *
 * SPDX-License-Identifier: MulanPSL-2.0
 */

#ifndef RVISS_RISCV64_PRIV_S_ENCODING_H
#define RVISS_RISCV64_PRIV_S_ENCODING_H

/* satp (0x180) */
#define SATP64_MODE (0xFull << 60)
#define SATP64_MODE_BARE (0ull << 60)
#define SATP64_MODE_SV39 (8ull << 60)
#define SATP64_MODE_SV48 (9ull << 60)

#endif /* RVISS_RISCV64_PRIV_S_ENCODING_H */
