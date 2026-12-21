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

    /* scause holds code 31 with either interrupt bit, even without delegation. */
    li t0, 0x800000000000001f
    csrw scause, t0
    csrrwi t1, scause, 31
    bne t1, t0, stop
    csrr t0, scause
    li t1, 31
    bne t0, t1, stop

    /* Reset in Bare. SUM is writable through both views even in Bare. */
    csrr t1, satp
    bnez t1, stop
    li t0, 1 << 18
    csrs mstatus, t0
    csrrc t1, sstatus, t0
    and t1, t1, t0
    bne t1, t0, stop
    csrr t1, mstatus
    and t1, t1, t0
    bnez t1, stop

    /* Sv39 is mandatory. Unsupported MODE must preserve ASID and PPN too. */
    li t2, 0x8000100000000123
    csrw satp, t2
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

    /* Each envcfg field is writable only with its own extension. */
    .set env_mask, 0
.ifdef SSTC
    .set env_mask, env_mask | (1 << 63)
.endif
.ifdef SVPBMT
    .set env_mask, env_mask | (1 << 62)
.endif
.ifdef ZICBOZ
    .set env_mask, env_mask | 0x80
.endif
.ifdef ZICBOM
    .set env_mask, env_mask | 0x70
.endif
    li t0, 0xc0000000000000f0
    csrw 0x30a, t0
    csrr t1, 0x30a
    li t2, env_mask
    bne t1, t2, stop
.ifdef SSTC
    li t1, -1
    csrw 0x14d, t1
    csrr t2, mip
    andi t2, t2, 32
    bnez t2, stop
    csrw 0x14d, zero
    csrr t2, mip
    andi t2, t2, 32
    beqz t2, stop
.endif
.ifdef RVB23
    /* M-mode trap entry sets MPP=M. Restore MPRV/MPP=S for the next probe. */
    .macro expect_pbmt_fault cause, addr, insn:vararg
    la t6, .Lpbmt_fault\@
    csrw mtvec, t6
    \insn
    j stop
    .balign 4
.Lpbmt_fault\@:
    csrr t6, mcause
    li a3, \cause
    bne t6, a3, stop
    csrr t6, mtval
    bne t6, \addr, stop
    csrw mstatus, t0
    .endm

    /* Translate VA 0x1000 to page 1 of a 64 KiB NAPOT range, PBMT=NC.
     * Use MPRV so instruction fetch remains in M-mode. */
    li t0, -1
    csrw pmpaddr0, t0
    csrwi pmpcfg0, 15
    la t0, root
    la t1, middle
    la t2, leaf
    srli t3, t1, 2
    ori t3, t3, 1
    sd t3, 0(t0)
    srli t3, t2, 2
    ori t3, t3, 1
    sd t3, 0(t1)
    la t4, region
    srli t3, t4, 2
    li t5, 0xa0000000000020c7  /* N, NC, PPN[3:0]=8, D, A, W, R, V */
    or t3, t3, t5
    sd t3, 8(t2)
    /* Map adjacent RAM pages as NC then IO. */
    la t3, data_pages
    srli t3, t3, 2
    li t5, 0x20000000000000c7  /* NC, D, A, W, R, V */
    or t6, t3, t5
    sd t6, 128(t2)
    sd t6, 144(t2) /* VA 0x12000 aliases 0x10000. */
    addi t3, t3, 1024
    li t5, 0x40000000000000c7  /* IO, D, A, W, R, V */
    or t6, t3, t5
    sd t6, 136(t2)
    srli t0, t0, 12
    li t1, 1 << 63
    or t0, t0, t1
    csrw satp, t0
    sfence.vma
    li t0, 0x20800  /* MPRV, MPP=S */
    li t1, 0x1000
    li t2, 0x1234
    csrs mstatus, t0
    sd t2, 0(t1)
    /* Misaligned NC and aligned IO are permitted. */
    li t5, 0x11000
    sd t2, 9(t1)
    ld t3, 9(t1)
    bne t2, t3, stop
    sd t2, 0(t5)
    /* RVISS matches physical reservations across aliases. A local store
     * leaves the reservation intact, but a completed SC consumes it. */
    li a4, 0x10000
    li a5, 0x12000
    lr.d t3, (a4)
    sd zero, 8(a4)
    sc.d t3, t2, (a5)
    bnez t3, stop
    sc.d t3, zero, (a4)
    beqz t3, stop
    ld t3, 0(a4)
    bne t3, t2, stop
    li t3, 0
    expect_pbmt_fault 7, t1, amoadd.d t3, t2, (t1)
    expect_pbmt_fault 7, t5, amoadd.d t3, t2, (t5)
    addi a2, t5, 1
    expect_pbmt_fault 5, a2, ld t3, 1(t5)
    bnez t3, stop
    /* A split store faults on the IO page before writing the NC byte. */
    expect_pbmt_fault 7, t5, sd t2, -1(t5)
    lbu t3, -1(t5)
    bnez t3, stop
    ld t3, 0(t5)
    bne t2, t3, stop
    csrc mstatus, t0
    csrw satp, zero
    add t4, t4, t1
    ld t3, 0(t4)
    bne t2, t3, stop

    /* Delegate an illegal instruction to S, then return via an S ECALL. */
    la t0, check_stval
    csrw stvec, t0
    la t0, resume_m
    csrw mtvec, t0
    csrwi medeleg, 4
    la t0, illegal_s
    csrw mepc, t0
    li t0, 1 << 11
    csrs mstatus, t0
    mret
illegal_s:
    .word 0xffffffff
    j stop
.balign 4
check_stval:
    csrr t0, scause
    li t1, 2
    bne t0, t1, stop
    csrr t0, stval
    li t1, 0xffffffff
    bne t0, t1, stop
    ecall
    j stop
.balign 4
resume_m:
    csrr t0, mcause
    li t1, 9
    bne t0, t1, stop
    csrw medeleg, zero
.endif
    csrw 0x30a, zero

.ifdef ZIHPM
    li t0, -1
    csrw 0xb03, t0
    csrwi 0x323, 1
    nop
    csrr t0, 0xc03
    bnez t0, stop
.ifdef SSCOFPMF
    csrr t0, 0xda0
    li t1, 8
    bne t0, t1, stop
    csrr t0, mip
    li t1, 0x2000
    and t0, t0, t1
    beqz t0, stop
    csrc mip, t1
.endif
.endif

    /* Use raw encodings for toolchains predating these extensions. */
.ifdef ZICOND
    li a0, 42
    .word 0x0e0555b3  /* czero.eqz a1,a0,zero */
    bnez a1, stop
    .word 0x0e0575b3  /* czero.nez a1,a0,zero */
    bne a0, a1, stop
.endif
.ifdef ZIMOP
    li a1, 42
    .word 0x81c545f3  /* mop.r.0 a1,a0 */
    bnez a1, stop
.endif
.ifdef ZCMOP
    .2byte 0x6081     /* c.mop.1 */
.endif
.ifdef ZAWRS
    .word 0x00d00073  /* wrs.nto */
    .word 0x01d00073  /* wrs.sto */
.endif
.ifdef ZICBOZ
    la a0, block
    li t0, -1
    sd t0, 0(a0)
    sd t0, 56(a0)
    addi a0, a0, 63
    .word 0x0045200f  /* cbo.zero (a0) */
    ld t0, -63(a0)
    ld t1, -7(a0)
    or t0, t0, t1
    bnez t0, stop
.endif
.ifdef ZICBOM
    la a0, block
    .word 0x0005200f  /* cbo.inval (a0) */
    .word 0x0015200f  /* cbo.clean (a0) */
    .word 0x0025200f  /* cbo.flush (a0) */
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
.balign 64
block:
    .zero 64
.ifdef MISALIGNED_NATIVE
.balign 8
scratch:
    .zero 16
.endif

.ifdef RVB23
.bss
.balign 4096
root:   .zero 4096
middle: .zero 4096
leaf:   .zero 4096
data_pages: .zero 8192
.balign 65536
region: .zero 65536
.endif
