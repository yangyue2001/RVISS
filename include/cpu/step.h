/*
 * SPDX-FileCopyrightText: 2026 ECOS Team <ecos-all@ict.ac.cn>
 *
 * SPDX-License-Identifier: MulanPSL-2.0
 */

#ifndef RVISS_CPU_STEP_H
#define RVISS_CPU_STEP_H

#include <common.h>
#include <cpu/exec.h>

/* 执行一次取指尝试，返回时已完成退休或同步陷阱入口。 */
ExecResult riscv_execute(void);
/* 执行一次指令尝试，然后处理可响应中断。WFI 唤醒时先处理可响应中断。 */
void riscv_step(void);
word_t riscv_query_intr(void);
/* 选取并接收当前可响应的中断，返回完整 cause，0 表示未接收。 */
word_t riscv_take_pending_interrupt(void);
bool riscv_wait_resume(
    void); /* any individually enabled IRQ, global enables ignored */

#endif /* RVISS_CPU_STEP_H */
