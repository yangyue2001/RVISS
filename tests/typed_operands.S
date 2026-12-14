/* RV64GC on minimal, run 256 steps and check the stopping PC against pass. */
    .text
    .globl _start
    .option norelax
    .option norvc
_start:
    la t0, fail
    csrw mtvec, t0

    /* x31 and uimm=31 have identical instruction bits but different meanings. */
    li t6, 0x100
    csrwi mscratch, 31
    csrrs t0, mscratch, t6
    li t1, 31
    bne t0, t1, fail
    csrrci t0, mscratch, 31
    li t1, 0x11f
    bne t0, t1, fail
    csrr t0, mscratch
    bne t0, t6, fail

    /* Read-only CSR. x0 and zero uimm suppress writes. x31 holding 0 does not. */
    csrrs t0, mhartid, zero
    csrrsi t1, mhartid, 0
    bne t0, t1, fail
    li t6, 0
    li a0, -1
    la t0, illegal
    csrw mtvec, t0
bad_write:
    csrrs a0, mhartid, t6
    j fail
illegal:
    csrr t0, mepc
    la t1, bad_write
    bne t0, t1, fail
    csrr t0, mcause
    li t1, 2
    bne t0, t1, fail
    li t1, -1
    bne a0, t1, fail
    la t0, resume
    csrw mepc, t0
    mret
resume:
    la t0, fail
    csrw mtvec, t0
    li t0, 1
    slli t1, t0, 63
    srai t1, t1, 63
    slliw t2, t0, 31
    sraiw t2, t2, 31
    bne t1, t2, fail
    bgez t2, fail

    /* Same register numbers in GPR and FPR, distinct input and output values. */
    li t0, 0x6000
    csrs mstatus, t0
    csrwi fflags, 0
    li a0, 9
    fcvt.d.w fa0, a0
    fsqrt.d fa1, fa0, rne
    fcvt.w.d a1, fa1, rtz
    li t0, 3
    bne a1, t0, fail
    fadd.d fa2, fa1, fa1, rne
    fmadd.d fa3, fa1, fa1, fa2, rne
    fcvt.w.d a3, fa3, rne
    li t0, 15
    bne a3, t0, fail

    /* Fixed funct3 on compare, sign injection and moves is not a rounding mode. */
    csrwi frm, 7
    fsgnjn.d fa4, fa3, fa3
    flt.d a4, fa4, fa3
    beqz a4, fail
    fmv.x.d a5, fa4
    fmv.d.x fa5, a5
    feq.d a5, fa4, fa5
    beqz a5, fail
    csrr t0, fflags
    bnez t0, fail
    li t0, 9
    bne a0, t0, fail
pass:
    j pass
fail:
    j fail
