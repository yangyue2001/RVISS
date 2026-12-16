/*
 * SPDX-FileCopyrightText: 2026 ECOS Team <ecos-all@ict.ac.cn>
 *
 * SPDX-License-Identifier: MulanPSL-2.0
 */

#ifndef RVISS_DIFFTEST_H
#define RVISS_DIFFTEST_H

/*
 * 外部 difftest 可以直接链接或 dlopen 本库。平台在 exec 调用之间通过
 * set_irq_lines 设置 hart 看到的中断电平。
 *
 * 这不是内部 CpuState 的内存布局，也不能当作 XiangShan 的寄存器镜像。
 * 库里只有 CPU 和 RAM，设备由外部平台驱动。
 * 复位 PC 和 RAM 范围来自编译这份库时的 CONFIG_MBASE、CONFIG_MSIZE、
 * CONFIG_PC_RESET_OFFSET。
 *
 * direction：DIFFTEST_TO_DUT 从 ref 读出，DIFFTEST_TO_REF 写进 ref。
 */

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

enum { DIFFTEST_TO_DUT = 0, DIFFTEST_TO_REF = 1 };

#define RVISS_REF_API __attribute__((visibility("default")))

/* 字段顺序与仿真器 IsaState 一致。sstatus 由 mstatus 导出，不是独立存储。 */
typedef struct {
  uint64_t gpr[32];
  uint64_t fpr[32];
  uint64_t pc;
  uint64_t priv;
  uint64_t mstatus;
  uint64_t sstatus;
  uint64_t mepc;
  uint64_t sepc;
  uint64_t mtval;
  uint64_t stval;
  uint64_t mtvec;
  uint64_t stvec;
  uint64_t mcause;
  uint64_t scause;
  uint64_t satp;
  uint64_t mip;
  uint64_t mie;
  uint64_t mscratch;
  uint64_t sscratch;
  uint64_t mideleg;
  uint64_t medeleg;
  uint64_t fcsr;
} RvissRefState;

/* 建 RAM、复位 CPU、进入可执行状态。可以再次调用，内存和寄存器都会清掉。 */
RVISS_REF_API void difftest_init(void);
/* 只拷 RAM。区间必须整个落在 RAM 内；n 为 0 时不访问 buf。 */
RVISS_REF_API void difftest_memcpy(uint64_t addr, void* buf, size_t n,
                                   bool direction);
/* 整份 RvissRefState，布局与 IsaState 相同。x0 固定为 0，mepc/sepc 的 bit0
 * 清掉，fcsr 只留低 8 位。sstatus 导出为可见读值，导入时忽略。导出时
 * mstatus.SD 按 FS/VS/XS 重算。mip 导出可见值，导入仅写软件位；
 * 外部 SEIP 为高时保留原有的 SEIP 软件位。 */
RVISS_REF_API void difftest_regcpy(void* dut, bool direction);
/* 调用 n 次 riscv_step()。等待或因中断唤醒的步可以零退休。 */
RVISS_REF_API void difftest_exec(uint64_t n);
/* 同步 hart 0 的四根硬件中断线。电平保持到下次更新。 */
RVISS_REF_API void difftest_set_irq_lines(bool hw_msip, bool hw_mtip,
                                          bool hw_meip, bool hw_seip);

#ifdef __cplusplus
}
#endif

#endif /* RVISS_DIFFTEST_H */
