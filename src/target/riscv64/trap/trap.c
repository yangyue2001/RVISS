/*
 * SPDX-FileCopyrightText: 2026 ECOS Team <ecos-all@ict.ac.cn>
 *
 * SPDX-License-Identifier: MulanPSL-2.0
 */

#include "trap.h"

#include <common.h>
#include <common/log.h>
#include <cpu/cpu.h>

#include "csr/priv-m/encoding.h"

/* The ISA selects the trap target. Devices never read private CPU CSRs. */
vaddr_t riscv_raise_trap(CpuArchState *arch, word_t cause, vaddr_t epc,
                         word_t tval) {
  bool is_intr = (cause & MCAUSE_INTERRUPT) != 0;
  word_t code = cause & MCAUSE_CODE;
  word_t delegation = is_intr ? arch->csr.mideleg : arch->csr.medeleg;
  bool to_s = arch->priv <= PRV_S && code < 64 && ((delegation >> code) & 1);
  word_t status = arch->csr.mstatus;
  word_t vector;
  if (to_s) {
    arch->csr.sepc = vaddr_bits(epc) & CSR_EPC_MASK;
    arch->csr.scause = cause;
    arch->csr.stval = tval;
    status = (status & ~(MSTATUS_SPP | MSTATUS_SPIE)) |
             (arch->priv == PRV_S ? MSTATUS_SPP : 0) |
             ((status & MSTATUS_SIE) ? MSTATUS_SPIE : 0);
    status &= ~MSTATUS_SIE;
    vector = arch->csr.stvec;
    arch->priv = PRV_S;
  } else {
    arch->csr.mepc = vaddr_bits(epc) & CSR_EPC_MASK;
    arch->csr.mcause = cause;
    arch->csr.mtval = tval;
    status = (status & ~(MSTATUS_MPP | MSTATUS_MPIE)) |
             ((word_t)arch->priv << MSTATUS_MPP_LOW) |
             ((status & MSTATUS_MIE) ? MSTATUS_MPIE : 0);
    status &= ~MSTATUS_MIE;
    vector = arch->csr.mtvec;
    arch->priv = PRV_M;
  }
  arch->csr.mstatus = status;
  vaddr_t target = vaddr_from_bits(vector & ~3ull);
  if ((vector & 3) == 1 && is_intr)
    target = vaddr_add(target, 4 * code);
  LogTrap("trap: %s=%lu epc=" FMT_VADDR " -> " FMT_VADDR " (priv -> %s)",
          is_intr ? "intr" : "exc", code, vaddr_bits(epc), vaddr_bits(target),
          cpu_priv_name(arch->priv));
  return target;
}
