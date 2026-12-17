/*
 * SPDX-FileCopyrightText: 2026 ECOS Team <ecos-all@ict.ac.cn>
 *
 * SPDX-License-Identifier: MulanPSL-2.0
 */

#ifndef RVISS_MACHINE_MACHINE_H
#define RVISS_MACHINE_MACHINE_H

#include <common.h>
#include <cpu/step.h>
#include <machine/run.h>
#include <memory/region.h>

/*
 * 板级描述：一台机器 = 内存图 + 设备清单 + 复位地址。
 * 部件登记映射与可选的 tick 回调。板卡清单决定实例数量和次序。
 * machine_init 先复位 CPU，再按清单映射，最后把中断线接上。
 * 不复位仿真器，也不装镜像。
 */

#define MACHINE_HART_MAX 1
#define MACHINE_NODE_MAX 16
#define MACHINE_PART_MAX 16

/* 一步为一个逻辑 tick，包括 WFI 等待；频率只用于模拟时间换算。 */
#define MACHINE_DEFAULT_TIMEBASE_HZ 10000000
#define MACHINE_DEFAULT_UART_HZ 3686400
#define MACHINE_TICKS_PER_MTIME 128
uint64_t machine_tick_hz(void);

typedef struct {
  char type[32];
  char id[32]; /* 留空表示匿名实例。 */
  paddr_t base;
  unsigned irq;       /* PLIC 源号。0 表示这路不接 PLIC */
  uint32_t clock_hz;  /* 16550 输入频率。 */
  unsigned reg_shift; /* 16550 的寄存器间距，按 log2(字节) 表示。 */
} MachineNode;

typedef struct MachineConfig {
  char name[64];
  char console[32]; /* UART ID；省略时使用清单中的第一路。 */

  paddr_t ram_base;
  size_t ram_size;
  vaddr_t reset_pc;
  unsigned hart_count;
  uint32_t timebase_hz;

  MachineNode node[MACHINE_NODE_MAX];
  int nr_node;
} MachineConfig;

/*
 * 每种设备一份。index 是同类设备在本次板卡清单中的序号，从 0 开始。
 */
typedef struct BoardPart {
  const char *type;
  size_t mmio_size;
  unsigned max_instances;
  MemObject (*init)(const MachineNode *node, unsigned index);
  bool (*irq_level)(unsigned index); /* 可选；返回接入 PLIC 的电平。 */
  void (*tick)(unsigned index); /* 可选；每个已映射实例每步一次。 */
} BoardPart;

typedef struct {
  const BoardPart *part;
  unsigned index;
  void *ctx;
} MachineDevice;

/* 设备文件在加载时调用。type 与板卡清单对应。 */
void machine_add_part(const BoardPart *part);

/* 复位 CPU，再按清单映射并接线。不复位仿真器。 */
bool machine_init(const MachineConfig *cfg);
void machine_shutdown(void);
const CpuState *machine_hart(unsigned index);
const MachineConfig *machine_config(void);
/* 自本次 machine_init 以来的累计值，按值返回以便跨多次运行比较。 */
MachineStats machine_stats(void);

/* 设备请求关机，运行循环在当前操作结束后停止，直到下次 machine_init。 */
void machine_request_halt(void);
bool machine_halted(void);

/* 按类型和 ID 查已映射的实例。id 为 NULL 时取清单中的第一个。 */
void *machine_device(const char *type, const char *id);

/* 在映射完成后确定源号和设备实例。每个执行步在仲裁前采样。 */
bool machine_connect_irqs(const MachineConfig *cfg,
                          const MachineDevice *devices);
HartInputs machine_sample_inputs(unsigned hart);

struct Uart16550;
struct Uart16550 *machine_console_uart(void);

/* 一步内先推进设备，允许宿主注入输入，再采样信号并推进 hart。 */
/* 已关机时冻结时间；设备在 tick 中请求关机时也返回 false，不再调度 hart。 */
bool machine_advance_time(void);
StepResult machine_step_hart(void);

#endif /* RVISS_MACHINE_MACHINE_H */
