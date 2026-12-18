/*
 * SPDX-FileCopyrightText: 2026 ECOS Team <ecos-all@ict.ac.cn>
 *
 * SPDX-License-Identifier: MulanPSL-2.0
 */

/* Run on the minimal board. Only the success path transmits on the UART. */
.text
.globl _start
_start:
    c.li t0, 7
    c.addi t0, -1
    li t1, 6
    bne t0, t1, stop

.ifdef ZBA
    sh1add t0, t0, t1
    li t1, 18
    bne t0, t1, stop
.endif

    csrr t0, misa
    andi t0, t0, 2
.ifdef FULL_B
    beqz t0, stop
.else
    bnez t0, stop
.endif

.ifdef ZICNTR
    rdcycle t0
    beqz t0, stop
.endif

    /* Unsupported MODE must preserve the previous ASID and PPN too. */
    li t2, 0
    li t0, 0x8000100000000123
    csrw satp, t0
.ifdef SV39
    mv t2, t0
.endif
    csrr t1, satp
    bne t1, t2, stop
    li t0, 0x9000200000000456
    csrw satp, t0
.ifdef SV48
    mv t2, t0
.endif
    csrr t1, satp
    bne t1, t2, stop
    li t0, 0xa000300000000789
    csrw satp, t0
    csrr t1, satp
    bne t1, t2, stop
    csrw satp, zero

    /* menvcfg.STCE, PBMTE and CBZE require Sstc, Svpbmt and Zicboz. */
    li t0, 0xc000000000000080
    csrw 0x30a, t0
    csrr t1, 0x30a
    bnez t1, stop

    /* Enable floating point. 0 / 0 must produce canonical NaN and set NV. */
    li t0, 0x6000
    csrs mstatus, t0
    fmv.w.x ft0, zero
    fdiv.s ft1, ft0, ft0
    fmv.x.w t0, ft1
    li t1, 0x7fc00000
    bne t0, t1, stop
    frflags t0
    li t1, 16
    bne t0, t1, stop

.ifdef MISALIGNED_NATIVE
    la t0, scratch
    li t1, 0x1234
    sd t1, 3(t0)
    ld t2, 3(t0)
    bne t1, t2, stop
.endif

    /* A zero immediate reads mhartid. A zero-valued register still requests
     * a write to this read-only CSR and must trap without changing rd. */
    csrrsi t1, mhartid, 0
    bnez t1, stop
    la t2, check_csr_fault
    csrw mtvec, t2
    li t0, 17
    csrrs t0, mhartid, t1
    j stop
.balign 4
check_csr_fault:
    csrr t2, mcause
    li t3, 2
    bne t2, t3, stop
    li t3, 17
    bne t0, t3, stop

    /* A faulting halfword store must not change the UART scratch byte. */
    li t0, 0x10000000
    li t1, 'A'
    sb t1, 7(t0)
    la t2, check_fault
    csrw mtvec, t2
    li t2, 'B'
    sh t2, 7(t0)
    j stop
.balign 4
check_fault:
    csrr t2, mcause
.ifdef MISALIGNED_NATIVE
    li t3, 7
.else
    li t3, 6
.endif
    bne t2, t3, stop
    csrr t2, mtval
    addi t3, t0, 7
    bne t2, t3, stop
    lbu t2, 7(t0)
    bne t2, t1, stop
    li t1, 'O'
    sb t1, 0(t0)
    li t1, 'K'
    sb t1, 0(t0)
stop:
    j stop
.ifdef MISALIGNED_NATIVE
.balign 8
scratch:
    .zero 16
.endif
