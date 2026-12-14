/* RV64GC, minimal board. Run for 256 steps and check that PC is pass. */
    .text
    .globl _start
    .option norelax
    .option norvc
_start:
    la t0, trap
    csrw mtvec, t0
    li t0, 0x6000
    csrc mstatus, t0

    /* Three traps: check cause, original EPC, tval, and that none retired. */
    li s5, 0
    li s1, 2
    li s2, 0x2108
    la s3, fld_off
    csrr s4, minstret
fld_off:
    .2byte 0x2108                 /* c.fld fa0, 0(a0), FS=Off */
    li s2, 0x8002
    la s3, reserved
    csrr s4, minstret
reserved:
    .2byte 0x8002                 /* reserved c.jr x0, not c.mv */
    li s1, 3
    la s3, breakpoint
    mv s2, s3
    csrr s4, minstret
breakpoint:
    .2byte 0x9002                 /* c.ebreak, not c.jalr or c.add */
    li t0, 3
    bne s5, t0, fail
    la t0, fail
    csrw mtvec, t0

    /* HINT, a six-bit shift, and C.JALR with rs1 == ra. */
    .2byte 0x0005                 /* c.addi x0,1 */
    li a0, 1
    .option rvc
    c.slli a0, 63
    c.srai a0, 63
    .option norvc
    li t0, -1
    bne a0, t0, fail
    la ra, target
    ori ra, ra, 1
    la t0, link
    .2byte 0x9082                 /* c.jalr ra */
link:
    j fail
target:
    bne ra, t0, fail

    /* f0 is legal for C.FLDSP. Exercise FP_LOAD, FP_R4 and FP_STORE. */
    li t0, 0x6000
    csrs mstatus, t0
    la sp, values
    .option rvc
    c.fldsp ft0, 0(sp)
    .option norvc
    fld ft1, 8(sp)
    fld ft2, 16(sp)
    fmadd.d ft3, ft0, ft1, ft2, rne
    fsd ft3, 24(sp)
    ld t0, 24(sp)
    li t1, 0x4024000000000000    /* 2 * 3 + 4 = 10 */
    bne t0, t1, fail
    j pass

    .option rvc
    .balign 4
    .option norvc
trap:
    csrr t0, minstret
    addi s4, s4, 1             /* only the preceding csrr retired */
    bne t0, s4, fail
    csrr t0, mcause
    bne t0, s1, fail
    csrr t0, mtval
    bne t0, s2, fail
    csrr t0, mepc
    bne t0, s3, fail
    addi s5, s5, 1
    addi t0, t0, 2
    csrw mepc, t0
    mret
pass:
    j pass
fail:
    j fail

    .data
    .balign 8
values:
    .double 2.0, 3.0, 4.0, 0.0
