/*
 * SPDX-FileCopyrightText: 2026 ECOS Team <ecos-all@ict.ac.cn>
 *
 * SPDX-License-Identifier: MulanPSL-2.0
 */

#include <cpu/cpu.h>
#include <cpu/decode.h>
#include <inttypes.h>
#include <memory/image.h>
#include <util/config.h>
#include <util/log.h>
#include <util/state.h>

#include "../../machine/machine.h"
#include "../engine.h"

void engine_init(void) {
  sim_reset();
  riscv_decode_init();
  if (rt_cfg.image == NULL) return;
  const paddr_t end = image_load(rt_cfg.image, machine_get()->ram_base);
  Assert(paddr_bits(end) != 0, "加载镜像失败: %s", rt_cfg.image);
  Log("image loaded, end = " FMT_PADDR, paddr_bits(end));
}

bool engine_step(void) {
  if (!sim_running()) return false;
  machine_advance();
  if (!sim_running()) return false;
  machine_update();
  return sim_running();
}

uint64_t engine_exec(uint64_t n) {
  uint64_t stepped = 0;
  while (stepped < n && sim_running()) {
    engine_step();
    stepped++;
  }
  if (sim_running()) {
    sim.halt_pc = cpu.pc;
    sim.state = SIM_STOPPED;
  }
  Log("steps = %" PRIu64, stepped);
  return stepped;
}
