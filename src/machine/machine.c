/*
 * SPDX-FileCopyrightText: 2026 ECOS Team <ecos-all@ict.ac.cn>
 *
 * SPDX-License-Identifier: MulanPSL-2.0
 */

#include <common.h>
#include <cpu/cpu.h>
#include <cpu/step.h>
#include <memory/region.h>
#include <memory/paddr.h>
#include <common/log.h>

#include "machine.h"

/*
 * 板卡 = CPU + 清单上的外设。
 * 先按清单映射并登记需要 tick 的实例，再统一接中断线。
 * 先复位 CPU，再登记外设，避免外设复位拉高的中断被清掉。
 * 仿真器复位和镜像不在这里。
 */

static struct {
  MachineConfig config;
  CpuState harts[MACHINE_HART_MAX];
} machine;

const CpuState* machine_hart(unsigned index) {
  return index < machine.config.hart_count ? &machine.harts[index] : NULL;
}

static struct {
  const BoardPart* part;
  unsigned instances;
} parts[MACHINE_PART_MAX];
static int nr_parts;

/* 只有带 tick 的实例进入热路径。保持板卡清单顺序，独立于 MMIO 区域。 */
static struct {
  void (*tick)(unsigned index);
  unsigned index;
} tickers[MACHINE_NODE_MAX];
static int nr_tickers;

static int part_index(const char* name) {
  for (int i = 0; i < nr_parts; i++) {
    if (strcmp(parts[i].part->name, name) == 0) return i;
  }
  return -1;
}

void machine_add_part(const BoardPart* part) {
  Assert(part != NULL && part->name != NULL && part->map != NULL,
         "板卡部件不完整");
  Assert(part_index(part->name) < 0, "设备 %s 重复注册", part->name);
  Assert(nr_parts < MACHINE_PART_MAX, "板卡部件超过上限 %d", MACHINE_PART_MAX);
  parts[nr_parts].part = part;
  nr_parts++;
}

bool machine_map(paddr_t base, size_t size, const MemObject* object) {
  Assert(object != NULL && object->ctx != NULL, "设备没有实例");
  if (!mem_region_add(base, size, object)) {
    fprintf(stderr, "%s: 无法映射 %s，基址 " FMT_PADDR "，大小 %zu\n",
            machine.config.name, object->name, paddr_bits(base), size);
    return false;
  }
  return true;
}

void* machine_device(const char* name) {
  Assert(name != NULL, "设备名字为空");
  for (int i = 0; i < mem_region_count(); i++) {
    const MemRegion* region = mem_region_at(i);
    if (strcmp(region->object.name, name) == 0) return region->object.ctx;
  }
  return NULL;
}

static bool machine_register(const MachineConfig* cfg) {
  Assert(cfg->nr_node >= 0 && cfg->nr_node <= MACHINE_NODE_MAX,
         "板卡设备数量非法");
  if (!mem_init(cfg->ram_base, cfg->ram_size) ||
      !mem_install_ram(cfg->ram_base, cfg->ram_size)) {
    fprintf(stderr, "%s: RAM 初始化失败\n", cfg->name);
    return false;
  }

  nr_tickers = 0;
  for (int i = 0; i < nr_parts; i++) parts[i].instances = 0;

  /* 按清单顺序映射，和链接顺序无关。 */
  for (int i = 0; i < cfg->nr_node; i++) {
    const char* name = cfg->node[i].name;
    const int p = part_index(name);
    if (p < 0) {
      fprintf(stderr, "%s: 当前构建没有设备 %s\n", cfg->name, name);
      return false;
    }
    const BoardPart* part = parts[p].part;
    const unsigned index = parts[p].instances;
    if (index >= part->max_instances) {
      fprintf(stderr, "%s: %s 最多支持 %u 个实例\n", cfg->name, name,
              part->max_instances);
      return false;
    }
    if (!part->map(&cfg->node[i], index)) return false;
    parts[p].instances++;
    if (part->tick) {
      tickers[nr_tickers].tick = part->tick;
      tickers[nr_tickers].index = index;
      nr_tickers++;
    }
  }
  return true;
}

bool machine_init(const MachineConfig* cfg) {
  if (cfg->hart_count != 1) {
    fprintf(stderr, "%s: 当前仅支持一个 hart，收到 %u\n", cfg->name,
            cfg->hart_count);
    return false;
  }
  machine.config = *cfg;
  /* 再次 init 先清空旧区间，否则同一块 RAM 会和自己重叠。 */
  mem_region_reset();
  Log("machine: %s", cfg->name);
  for (unsigned i = 0; i < cfg->hart_count; i++) {
    cpu_reset(&machine.harts[i], cfg->reset_pc);
    machine.harts[i].csr.mhartid = i;
  }
  return machine_register(&machine.config) &&
         machine_connect_irqs(&machine.config);
}

void machine_advance_time(void) {
  for (int i = 0; i < nr_tickers; i++) tickers[i].tick(tickers[i].index);
}

StepResult machine_step_hart(void) {
  CpuState* hart = &machine.harts[0];
  hart->inputs = machine_sample_inputs(0);
  return riscv_step(hart);
}
