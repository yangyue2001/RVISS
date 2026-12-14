/* A newly sampled CLINT interrupt is handled after the current instruction retires. */
/* Run with --steps 64 and check that the stopping PC is pass. */
.section .text
.global _start
.balign 4
_start:
    la t0, handler
    csrw mtvec, t0
    li t0, 0x02000000
    sw zero, 0(t0)
    csrsi mie, 8
    li t1, 8
    csrs mstatus, t1
    li s0, 0
    li t1, 1
    sw t1, 0(t0)
    addi s0, s0, 1
after_add:
    j fail

.balign 4
handler:
    li t0, 1
    bne s0, t0, fail
    csrr t0, mepc
    la t1, after_add
    bne t0, t1, fail
    csrr t0, mcause
    li t1, 0x8000000000000003
    bne t0, t1, fail
pass:
    j pass
fail:
    j fail
