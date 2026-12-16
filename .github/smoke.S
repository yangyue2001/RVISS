/*
 * SPDX-FileCopyrightText: 2026 ECOS Team <ecos-all@ict.ac.cn>
 *
 * SPDX-License-Identifier: MulanPSL-2.0
 */

/* Run on the minimal board. Only the success path writes to the UART. */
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

    li t0, 0x10000000
    li t1, 'O'
    sb t1, 0(t0)
    li t1, 'K'
    sb t1, 0(t0)
stop:
    j stop
