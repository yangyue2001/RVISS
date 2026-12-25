/*
 * SPDX-FileCopyrightText: 2026 ECOS Team <ecos-all@ict.ac.cn>
 *
 * SPDX-License-Identifier: MulanPSL-2.0
 */

#ifndef RVISS_RISCV64_MMU_ENCODING_H
#define RVISS_RISCV64_MMU_ENCODING_H
#include <autoconf.h>
#include <common.h>

/* Sv39/Sv48: 4 KiB pages, 9 bits per level, 8-byte PTEs, PPN at bit 10. */
#define RISCV_PAGE_SHIFT 12
#define RISCV_PAGE_SIZE (UINT64_C(1) << RISCV_PAGE_SHIFT)
#define RISCV_VPN_BITS 9
#define RISCV_PTE_BYTES 8
#define RISCV_PTE_PPN_SHIFT 10
#define RISCV_PPN_BITS 44
#define RISCV_PA_BITS 56
#define RISCV_SV39_LEVELS 3
#define RISCV_SV39_VA_BITS 39
#define RISCV_SV48_LEVELS 4
#define RISCV_SV48_VA_BITS 48

#define PTE_V (UINT64_C(1) << 0)
#define PTE_R (UINT64_C(1) << 1)
#define PTE_W (UINT64_C(1) << 2)
#define PTE_X (UINT64_C(1) << 3)
#define PTE_U (UINT64_C(1) << 4)
#define PTE_G (UINT64_C(1) << 5)
#define PTE_A (UINT64_C(1) << 6)
#define PTE_D (UINT64_C(1) << 7)
#define PTE_PERMISSIONS (PTE_R | PTE_W | PTE_X | PTE_U | PTE_A | PTE_D)
#define PTE_RSW (UINT64_C(3) << 8)
#define PTE_PPN (((UINT64_C(1) << RISCV_PPN_BITS) - 1) << RISCV_PTE_PPN_SHIFT)
#define PTE_PBMT_SHIFT 61
#define PTE_PBMT (UINT64_C(3) << PTE_PBMT_SHIFT)
#define PTE_N (UINT64_C(1) << 63)

/* Enabled extensions move bits from the common check to the leaf format. */
#ifdef CONFIG_RV_SVPBMT
#define PTE_SVPBMT_MASK PTE_PBMT
#else
#define PTE_SVPBMT_MASK UINT64_C(0)
#endif
#ifdef CONFIG_RV_SVNAPOT
#define PTE_SVNAPOT_MASK PTE_N
#else
#define PTE_SVNAPOT_MASK UINT64_C(0)
#endif

#define PTE_LEAF_EXT_MASK (PTE_SVPBMT_MASK | PTE_SVNAPOT_MASK)
#define PTE_RESERVED ((UINT64_C(0x3ff) << 54) & ~PTE_LEAF_EXT_MASK)
#define PTE_NONLEAF_RESERVED_MASK (PTE_U | PTE_A | PTE_D | PTE_LEAF_EXT_MASK)

#define NAPOT_64K_SHIFT 16
#define NAPOT_64K_MASK                                                         \
  ((UINT64_C(1) << (NAPOT_64K_SHIFT - RISCV_PAGE_SHIFT)) - 1)
#define NAPOT_64K_PPN UINT64_C(0x8)

#endif /* RVISS_RISCV64_MMU_ENCODING_H */
