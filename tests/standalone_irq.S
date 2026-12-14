/* minimal 板从 CLINT MSIP 收到中断。处理程序同时核对 cause、EPC 和退休顺序。 */
/* 使用 --steps 64 运行，检查停止 PC 是否为 pass。 */
.section .text
.global _start
.balign 4
_start:
    la t0, handler
    csrw mtvec, t0
    li t0, 0x02000000
    li t1, 1
    sw t1, 0(t0)
    csrsi mie, 8
    li s0, 0
    la t0, resume
    csrw mepc, t0
    li t0, 0x1880          /* MPP=M, MPIE=1, MIE=0 */
    csrw mstatus, t0
    mret
resume:
    addi s0, s0, 1
    j fail
.balign 4
handler:
    bnez s0, fail
    csrr t0, mepc
    la t1, resume
    bne t0, t1, fail
    csrr t0, mcause
    li t1, 0x8000000000000003
    bne t0, t1, fail
pass:
    j pass
fail:
    j fail
