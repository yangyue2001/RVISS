/*
 * SPDX-FileCopyrightText: 2026 ECOS Team <ecos-all@ict.ac.cn>
 *
 * SPDX-License-Identifier: MulanPSL-2.0
 */

#include "trap.h"

#include <common.h>
#include <cpu/cpu.h>
#include <util/log.h>

#include "csr.h"
#include "csr/priv-m/encoding.h"

/* trap 目标只由 ISA 决定；设备不读取 CPU 的私有 CSR。 */
vaddr_t riscv_raise_trap(word_t cause, vaddr_t epc, word_t tval) {
  bool is_intr = (cause & MCAUSE_INTERRUPT) != 0;
  word_t code = cause & MCAUSE_CODE;
  word_t delegation = is_intr ? cpu.csr.mideleg : cpu.csr.medeleg;
  bool to_s = cpu.priv <= PRV_S && code < 64 && ((delegation >> code) & 1);
  word_t status = cpu.csr.mstatus;
  word_t vector;
  if (to_s) {
    cpu.csr.sepc = vaddr_bits(epc) & CSR_EPC_MASK;
    cpu.csr.scause = cause;
    cpu.csr.stval = tval;
    status = (status & ~(MSTATUS_SPP | MSTATUS_SPIE)) |
             (cpu.priv == PRV_S ? MSTATUS_SPP : 0) |
             ((status & MSTATUS_SIE) ? MSTATUS_SPIE : 0);
    status &= ~MSTATUS_SIE;
    vector = cpu.csr.stvec;
    cpu.priv = PRV_S;
  } else {
    cpu.csr.mepc = vaddr_bits(epc) & CSR_EPC_MASK;
    cpu.csr.mcause = cause;
    cpu.csr.mtval = tval;
    status = (status & ~(MSTATUS_MPP | MSTATUS_MPIE)) |
             ((word_t)cpu.priv << 11) |
             ((status & MSTATUS_MIE) ? MSTATUS_MPIE : 0);
    status &= ~MSTATUS_MIE;
    vector = cpu.csr.mtvec;
    cpu.priv = PRV_M;
  }
  cpu.csr.mstatus = status;
  vaddr_t target = vaddr_from_bits(vector & ~3ull);
  if ((vector & 3) == 1 && is_intr) target = vaddr_add(target, 4 * code);
  LogTrap("trap: %s=%lu epc=" FMT_VADDR " -> " FMT_VADDR " (priv -> %s)",
          is_intr ? "intr" : "exc", code, vaddr_bits(epc), vaddr_bits(target),
          cpu_priv_name(cpu.priv));
  return target;
}
