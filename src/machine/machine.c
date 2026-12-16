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
 * 外设在自己的 part 里登记。这里只做两轮：
 * 先按清单 map，再 connect。接线时所有实例都已经存在。
 * 先复位 CPU，再登记外设，避免外设复位拉高的中断被清掉。
 * 仿真器复位和镜像不在这里。
 */

static CpuState cpu;

const CpuState* machine_cpu(void) { return &cpu; }

static MachineConfig active;

static struct {
  const BoardPart* part;
  unsigned instances;
} parts[MACHINE_PART_MAX];
static int nr_parts;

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
            active.name, object->name, paddr_bits(base), size);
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

  for (int i = 0; i < nr_parts; i++) parts[i].instances = 0;

  /* 按清单顺序映射，和链接顺序无关。 */
  for (int i = 0; i < cfg->nr_node; i++) {
    const char* name = cfg->node[i].name;
    const int p = part_index(name);
    if (p < 0) {
      fprintf(stderr, "%s: 当前构建没有设备 %s\n", cfg->name, name);
      return false;
    }
    if (parts[p].instances >= parts[p].part->max_instances) {
      fprintf(stderr, "%s: %s 最多支持 %u 个实例\n", cfg->name, name,
              parts[p].part->max_instances);
      return false;
    }
    if (!parts[p].part->map(&cfg->node[i], parts[p].instances)) return false;
    parts[p].instances++;
  }

  for (int p = 0; p < nr_parts; p++) {
    if (!parts[p].instances || parts[p].part->connect == NULL) continue;
    parts[p].part->connect();
  }
  return true;
}

bool machine_init(const MachineConfig* cfg) {
  active = *cfg;
  /* 再次 init 先清空旧区间，否则同一块 RAM 会和自己重叠。 */
  mem_region_reset();
  Log("machine: %s", active.name);
  cpu_reset(&cpu, cfg->reset_pc);
  return machine_register(&active) && machine_connect_irqs(&active);
}

void machine_tick_devices(void) {
  for (int i = 0; i < mem_region_count(); i++) {
    const MemObject* object = &mem_region_at(i)->object;
    if (object->update != NULL) object->update(object->ctx);
  }
}

StepResult machine_step_hart(void) {
  cpu.inputs = machine_sample_inputs();
  return riscv_step(&cpu);
}
