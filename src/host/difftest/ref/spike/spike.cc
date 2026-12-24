/*
 * SPDX-FileCopyrightText: 2026 ECOS Team <ecos-all@ict.ac.cn>
 *
 * SPDX-License-Identifier: MulanPSL-2.0
 */

#include "../../ref.h"
#include <cstdlib>
#include <cstring>
#include <iostream>
#include <memory>
#include <riscv/mmu.h>
#include <riscv/processor.h>
#include <riscv/simif.h>
#include <stdexcept>
#include <string>

namespace {

std::string spike_isa(const RefConfig &config) {
  std::string isa = "rv64";
  for (size_t i = 0; i < config.extension_count; ++i) {
    const char *ext = config.extensions[i];
    if (ext[1])
      isa += '_';
    isa += ext;
  }
  if (config.misaligned)
    isa += "_zicclsm";
  return isa + "_svade";
}

/* The host supplies the reset image. Spike owns all subsequent RAM accesses. */
class Spike final : public simif_t, private memtracer_t {
  cfg_t cfg;
  std::string isa;
  reg_t base;
  size_t size;
  RefMmio mmio;
  RefStore store;
  std::unique_ptr<char[], decltype(&std::free)> ram;
  std::map<size_t, processor_t *> harts;
  std::unique_ptr<processor_t> cpu;
  bool inputs_valid = false;
  uint64_t last_time = 0;
  reg_t last_irqs = 0;

  bool interested_in_range(uint64_t begin, uint64_t end,
                           access_type type) override {
    return type == STORE && begin >= base && end <= base + size;
  }

  void trace(uint64_t addr, size_t len, access_type) override {
    // Spike traces CBO.ZERO before clearing the block. Defer reading the
    // bytes until step() returns, just like ordinary stores.
    store(addr, len,
          reinterpret_cast<const uint8_t *>(ram.get() + (addr - base)));
  }

  void clean_invalidate(uint64_t, size_t, bool, bool) override {}

  void sync_inputs(state_t &s, const HartInputs &inputs) {
    if (!inputs_valid || inputs.time != last_time) {
      s.time->sync(inputs.time);
      last_time = inputs.time;
    }

    constexpr reg_t lines = MIP_MSIP | MIP_MTIP | MIP_MEIP | MIP_SEIP;
    const reg_t irqs =
        (inputs.msip ? MIP_MSIP : 0) | (inputs.mtip ? MIP_MTIP : 0) |
        (inputs.meip ? MIP_MEIP : 0) | (inputs.seip ? MIP_SEIP : 0);
    if (!inputs_valid || irqs != last_irqs) {
      /* Drive both edges without touching Spike's software SEIP or STIP. */
      s.mip->backdoor_write_with_mask(lines, irqs);
      last_irqs = irqs;
    }
    inputs_valid = true;
  }

public:
  Spike(const RefConfig &config, const ImageLayout &image)
      : simif_t(), isa(spike_isa(config)), base(config.base),
        size(config.ram_size), mmio(config.mmio), store(config.store),
        ram(static_cast<char *>(std::calloc(size, 1)), std::free) {
    if (!ram)
      throw std::bad_alloc();
    if (!mem_cfg_t::check_if_supported(base, size))
      throw std::invalid_argument("invalid or unaligned RAM layout");
    // Both memories start zeroed. Read final bytes even for overlapping loads.
    for (size_t i = 0; i < image.count; ++i) {
      const auto [offset, length] = image.ranges[i];
      if (offset > size || length > size - offset)
        throw std::invalid_argument("image range outside RAM");
      std::memcpy(ram.get() + offset, config.ram + offset, length);
    }

    cfg.isa = isa.c_str();
    cfg.priv = "MSU";
    cfg.pmpregions = config.pmp_entries;
    if (cfg.pmpregions)
      cfg.pmpgranularity = config.pmp_granularity_bytes;
    cfg.mem_layout = {mem_cfg_t(base, size)};
    cpu = std::make_unique<processor_t>(cfg.isa, cfg.priv, &cfg, this, 0, false,
                                        stderr, std::cerr);
    harts.emplace(0, cpu.get());
    cpu->set_max_vaddr_bits(config.paging_bits);
    cpu->reset();
    if (store)
      cpu->get_mmu()->register_memtracer(this);

    /* Match RVISS reset values before the first comparison. Spike normally
     * installs a permissive PMP region and initializes the FPRs to NaNs. */
    cpu->get_state()->pc = config.reset_pc;
    cpu->get_state()->FPR.reset(freg_t{{0, UINT64_MAX}});
    if (cfg.pmpregions) {
      cpu->put_csr(CSR_PMPCFG0, 0);
      cpu->put_csr(CSR_PMPADDR0, 0);
    }
  }

  char *addr_to_mem(reg_t addr) override {
    const reg_t offset = addr - base;
    return offset < size ? ram.get() + offset : nullptr;
  }
  bool mmio_fetch(reg_t, size_t, uint8_t *) override { return false; }
  bool mmio_load(reg_t addr, size_t len, uint8_t *dst) override {
    return mmio.load && mmio.load(addr, len, dst);
  }
  bool mmio_store(reg_t addr, size_t len, const uint8_t *src) override {
    return mmio.store && mmio.store(addr, len, src);
  }
  void proc_reset(unsigned) override {}
  const cfg_t &get_cfg() const override { return cfg; }
  const std::map<size_t, processor_t *> &get_harts() const override {
    return harts;
  }
  const char *get_symbol(uint64_t) override { return nullptr; }

  bool step(const HartInputs &inputs) {
    state_t *s = cpu->get_state();
    sync_inputs(*s, inputs);
    cpu->step(1);
    return !s->critical_error && !s->debug_mode;
  }

  void get_state(ArchState &out) const {
    const state_t *s = cpu->get_state();
    out.pc = s->pc;
    out.priv = s->prv;
    for (size_t i = 0; i < 32; ++i) {
      out.gpr[i] = s->XPR[i];
      out.fpr[i] = s->FPR[i].v[0];
    }
    out.fcsr = (s->frm->read() << 5) | s->fflags->read();
    out.minstret = s->minstret->read();
    out.mip = s->mip->read();
    out.mie = s->mie->read();
    /* Spike clears in_wfi on the next step if a wakeup is already pending. */
    out.waiting = s->in_wfi && !(out.mip & out.mie);
    out.mideleg = s->mideleg->read();
    out.mstatus = s->mstatus->read();
    out.mepc = s->mepc->read();
    out.mcause = s->mcause->read();
    out.mtval = s->mtval->read();
    out.sepc = s->sepc->read();
    out.scause = s->scause->read();
    out.stval = s->stval->read();
  }
};

void *create(const RefConfig *config, const ImageLayout *image) {
  try {
    return new Spike(*config, *image);
  } catch (const std::exception &e) {
    std::cerr << "Spike initialization: " << e.what() << '\n';
  } catch (...) {
    std::cerr << "Spike initialization failed\n";
  }
  return nullptr;
}

bool step(void *ref, const HartInputs *inputs) {
  try {
    return static_cast<Spike *>(ref)->step(*inputs);
  } catch (const std::exception &e) {
    std::cerr << "Spike step: " << e.what() << '\n';
  } catch (...) {
    std::cerr << "Spike step failed\n";
  }
  return false;
}

} // namespace

extern "C" const RefOps spike_ops = {
    .name = "spike",
    .create = create,
    .destroy = [](void *ref) { delete static_cast<Spike *>(ref); },
    .step = step,
    .get_state =
        [](void *ref, ArchState *state) {
          static_cast<Spike *>(ref)->get_state(*state);
        },
};
