/*
 * SPDX-FileCopyrightText: 2026 ECOS Team <ecos-all@ict.ac.cn>
 *
 * SPDX-License-Identifier: MulanPSL-2.0
 */

#ifndef RVISS_RISCV64_PRIV_M_ENCODING_H
#define RVISS_RISCV64_PRIV_M_ENCODING_H

/* misa (0x301) */
#define MISA_MXL_64 (2ull << 62) /* XLEN = 64 */
#define MISA_A (1ull << 0)       /* atomic */
#define MISA_B (1ull << 1)       /* bit manipulation */
#define MISA_C (1ull << 2)       /* compressed */
#define MISA_D (1ull << 3)       /* double-precision FP */
#define MISA_F (1ull << 5)       /* single-precision FP */
#define MISA_I (1ull << 8)       /* base integer */
#define MISA_M (1ull << 12)      /* integer multiply/divide */
#define MISA_S (1ull << 18)      /* supervisor */
#define MISA_U (1ull << 20)      /* user */

/* mstatus (0x300); sstatus shares these bit positions. */
#define MSTATUS_SIE (1ull << 1)  /* S-mode interrupt enable */
#define MSTATUS_MIE (1ull << 3)  /* M-mode interrupt enable */
#define MSTATUS_SPIE (1ull << 5) /* S-mode previous interrupt enable */
#define MSTATUS_MPIE (1ull << 7) /* M-mode previous interrupt enable */
#define MSTATUS_SPP (1ull << 8)  /* privilege before S-mode trap: 0=U, 1=S */
#define MSTATUS_VS (3ull << 9)   /* vector unit state */
#define MSTATUS_VS_DIRTY (3ull << 9)    /* dirty */
#define MSTATUS_MPP (3ull << 11)        /* privilege before M-mode trap */
#define MSTATUS_MPP_U (0ull << 11)      /* U-mode */
#define MSTATUS_MPP_S (1ull << 11)      /* S-mode */
#define MSTATUS_MPP_M (3ull << 11)      /* M-mode */
#define MSTATUS_FS (3ull << 13)         /* FP unit state */
#define MSTATUS_FS_OFF (0ull << 13)     /* off */
#define MSTATUS_FS_INITIAL (1ull << 13) /* initial */
#define MSTATUS_FS_CLEAN (2ull << 13)   /* clean */
#define MSTATUS_FS_DIRTY (3ull << 13)   /* dirty */
#define MSTATUS_XS (3ull << 15) /* additional extension state, read-only */
#define MSTATUS_XS_DIRTY (3ull << 15) /* dirty */
#define MSTATUS_MPRV (1ull << 17)     /* use MPP for load/store privilege */
#define MSTATUS_SUM (1ull << 18)      /* allow S-mode access to U-mode pages */
#define MSTATUS_MXR (1ull << 19)      /* make executable pages readable */
#define MSTATUS_TVM (1ull << 20)      /* trap S-mode virtual memory ops */
#define MSTATUS_TW (1ull << 21)       /* trap S-mode WFI */
#define MSTATUS_TSR (1ull << 22)      /* trap S-mode SRET */
#define MSTATUS_UXL (3ull << 32)      /* U-mode XLEN encoding */
#define MSTATUS_UXL_64 (2ull << 32) /* XLEN = 64 */
#define MSTATUS_SXL (3ull << 34)    /* S-mode XLEN encoding */
#define MSTATUS_SXL_64 (2ull << 34) /* XLEN = 64 */
#define MSTATUS_SD (1ull << 63)     /* FS/VS/XS dirty, read-only */
#define MSTATUS_MPP_HIGH 12
#define MSTATUS_MPP_LOW 11

/* mie, mip and mideleg use the same interrupt bit positions. */
#define MIP_SSIP (1ull << 1)  /* S-mode software interrupt pending */
#define MIP_MSIP (1ull << 3)  /* M-mode software interrupt pending */
#define MIP_STIP (1ull << 5)  /* S-mode timer interrupt pending */
#define MIP_MTIP (1ull << 7)  /* M-mode timer interrupt pending */
#define MIP_SEIP (1ull << 9)  /* S-mode external interrupt pending */
#define MIP_MEIP (1ull << 11) /* M-mode external interrupt pending */
#define MIP_LCOFIP (1ull << 13)

/* mcounteren (0x306) and mcountinhibit (0x320) */
#define MCOUNTEREN_CY (1ull << 0)    /* cycle (Zicntr) */
#define MCOUNTEREN_TM (1ull << 1)    /* time (Zicntr) */
#define MCOUNTEREN_IR (1ull << 2)    /* instret (Zicntr) */
#define MCOUNTINHIBIT_CY (1ull << 0) /* inhibit cycle counter increment */
#define MCOUNTINHIBIT_IR (1ull << 2) /* inhibit instret counter increment */

/* With C enabled, mepc and sepc always have bit 0 clear. */
#define CSR_EPC_MASK (~1ull)

/* mcause and scause */
#define MCAUSE_INTERRUPT (1ull << 63)
#define MCAUSE_CODE ((1ull << 63) - 1) /* exception/interrupt code [62:0] */

/* menvcfg (0x30A) */
#define MENVCFG_FIOM (1ull << 0)
#define ENVCFG_CBIE (3ull << 4)
#define ENVCFG_CBIE_RESERVED (2ull << 4)
#define ENVCFG_CBCFE (1ull << 6)
#define ENVCFG_CBZE (1ull << 7)
#define MENVCFG_PBMTE (1ull << 62)
#define MENVCFG_STCE (1ull << 63)

/* pmpaddr0-63 */
#define PMPADDR_ADDR_RV64 ((1ull << 54) - 1) /* paddr[55:2], bits 53:0 */

#endif /* RVISS_RISCV64_PRIV_M_ENCODING_H */
