/*
 * SPDX-FileCopyrightText: 2026 ECOS Team <ecos-all@ict.ac.cn>
 *
 * SPDX-License-Identifier: MulanPSL-2.0
 */

#include <cpu/cpu.h>
#include <cpu/csr_list.h>
#include <cpu/decode.h>
#include <cpu/step.h>
#include <difftest.h>
#include <memory/paddr.h>
#include <autoconf.h>

#include "../../machine/machine.h"
#include "csr.h"

/*
 * 外部 difftest 看到的是一份扁平寄存器镜像。
 * 写入不走 CSR 指令的 WARL：对方要的是把已有体系结构状态对齐过来。
 * 平台在 exec 调用之间更新中断电平，REF 复用模拟器的单步和中断仲裁。
 */

static word_t ref_peek(word_t addr) {
  word_t value = 0;
  if (!csr_peek(&cpu, addr, &value)) return 0;
  return value;
}

static void ref_export(RvissRefState* out) {
  memset(out, 0, sizeof(*out));
  for (int i = 0; i < 32; i++) {
    out->gpr[i] = cpu.gpr[i];
    out->fpr[i] = cpu.fpr[i];
  }
  out->gpr[0] = 0;
  out->pc = vaddr_bits(cpu.pc);
  out->priv = (uint64_t)cpu.priv;
  out->mstatus = ref_peek(CSR_MSTATUS);
  out->sstatus = ref_peek(CSR_SSTATUS);
  out->mepc = ref_peek(CSR_MEPC);
  out->sepc = ref_peek(CSR_SEPC);
  out->mtval = ref_peek(CSR_MTVAL);
  out->stval = ref_peek(CSR_STVAL);
  out->mtvec = ref_peek(CSR_MTVEC);
  out->stvec = ref_peek(CSR_STVEC);
  out->mcause = ref_peek(CSR_MCAUSE);
  out->scause = ref_peek(CSR_SCAUSE);
  out->satp = ref_peek(CSR_SATP);
  out->mip = ref_peek(CSR_MIP);
  out->mie = ref_peek(CSR_MIE);
  out->mscratch = ref_peek(CSR_MSCRATCH);
  out->sscratch = ref_peek(CSR_SSCRATCH);
  out->mideleg = ref_peek(CSR_MIDELEG);
  out->medeleg = ref_peek(CSR_MEDELEG);
  out->fcsr = ref_peek(CSR_FCSR);
}

static void ref_import(const RvissRefState* in) {
  Assert(in->priv == PRV_U || in->priv == PRV_S || in->priv == PRV_M,
         "difftest priv 只能是 U/S/M，收到 %lu", (unsigned long)in->priv);
  for (int i = 0; i < 32; i++) {
    cpu.gpr[i] = in->gpr[i];
    cpu.fpr[i] = in->fpr[i];
  }
  cpu.gpr[0] = 0;
  cpu.csr.fcsr = in->fcsr & (FCSR_FFLAGS | FCSR_FRM);
  cpu.pc = vaddr_from_bits(in->pc);
  cpu.priv = (Priv)in->priv;
  cpu.csr.mstatus = in->mstatus;
  cpu.csr.mepc = in->mepc & CSR_EPC_MASK;
  cpu.csr.sepc = in->sepc & CSR_EPC_MASK;
  cpu.csr.mtval = in->mtval;
  cpu.csr.stval = in->stval;
  cpu.csr.mtvec = in->mtvec;
  cpu.csr.stvec = in->stvec;
  cpu.csr.mcause = in->mcause;
  cpu.csr.scause = in->scause;
  cpu.csr.satp = in->satp;
  /* SEIP 读值包含外部电平。线为高时，快照无法区分软件位，沿用已有软件位。 */
  const word_t seip = cpu.hw_seip ? cpu.csr.mip : in->mip;
  cpu.csr.mip = (in->mip & (MIP_SSIP | MIP_STIP)) | (seip & MIP_SEIP);
  cpu.csr.mie = in->mie;
  cpu.csr.mscratch = in->mscratch;
  cpu.csr.sscratch = in->sscratch;
  cpu.csr.mideleg = in->mideleg;
  cpu.csr.medeleg = in->medeleg;
}

void difftest_init(void) {
  MachineConfig cfg = {
      .name = "ref",
      .ram_base = paddr_from_bits(CONFIG_MBASE),
      .ram_size = CONFIG_MSIZE,
      .reset_pc = vaddr_from_bits(CONFIG_MBASE + CONFIG_PC_RESET_OFFSET),
      .nr_node = 0,
  };
  riscv_decode_init();
  machine_init(&cfg);
}

void difftest_memcpy(uint64_t addr, void* buf, size_t n, bool direction) {
  if (n == 0) return;
  Assert(buf != NULL, "difftest_memcpy 缓冲区为空");
  const paddr_t paddr = paddr_from_bits(addr);
  Assert(mem_in_ram(paddr, n),
         "difftest_memcpy 越出 RAM: " FMT_PADDR " 长度 %zu", addr, n);
  uint8_t* host = mem_host_ptr(paddr);
  if (direction == DIFFTEST_TO_REF) {
    memcpy(host, buf, n);
  } else {
    memcpy(buf, host, n);
  }
}

void difftest_regcpy(void* dut, bool direction) {
  Assert(dut != NULL, "difftest_regcpy 缓冲区为空");
  if (direction == DIFFTEST_TO_REF) {
    ref_import(dut);
  } else {
    ref_export(dut);
  }
}

void difftest_exec(uint64_t n) {
  for (uint64_t stepped = 0; stepped < n; stepped++) {
    riscv_step();
  }
}

void difftest_set_irq_lines(bool hw_msip, bool hw_mtip, bool hw_meip,
                            bool hw_seip) {
  cpu.hw_msip = hw_msip;
  cpu.hw_mtip = hw_mtip;
  cpu.hw_meip = hw_meip;
  cpu.hw_seip = hw_seip;
}
