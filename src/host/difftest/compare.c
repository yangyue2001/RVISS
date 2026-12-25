/*
 * SPDX-FileCopyrightText: 2026 ECOS Team <ecos-all@ict.ac.cn>
 *
 * SPDX-License-Identifier: MulanPSL-2.0
 */

#include "difftest.h"
#include <cpu/interrupt.h>
#include <inttypes.h>
#include <stdio.h>
#include <string.h>

static bool same(const char *name, uint64_t dut, uint64_t ref) {
  if (dut == ref)
    return true;
  fprintf(stderr, "  %s: DUT=0x%016" PRIx64 " REF=0x%016" PRIx64 "\n", name,
          dut, ref);
  return false;
}

static bool compare_regs(char prefix, const uint64_t *dut,
                         const uint64_t *ref) {
  if (memcmp(dut, ref, 32 * sizeof(*dut)) == 0)
    return true;

  bool match = true;
  for (unsigned i = 0; i < 32; ++i) {
    if (dut[i] == ref[i])
      continue;
    char name[4];
    snprintf(name, sizeof(name), "%c%u", prefix, i);
    match &= same(name, dut[i], ref[i]);
  }
  return match;
}

bool compare_state(const CpuState *dut, const ArchState *ref) {
  const CpuArchState *arch = &dut->arch;
  bool match = same("pc", vaddr_bits(arch->pc), ref->pc);
  match &= same("priv", arch->priv, ref->priv);
  match &= same("waiting", dut->wfi_sleep, ref->waiting);
  match &= compare_regs('x', arch->gpr, ref->gpr);
  match &= compare_regs('f', arch->fpr, ref->fpr);
  match &= same("mip", cpu_read_mip(dut), ref->mip);
  /* Compare the interrupt enable and privilege stacks: xIE, xPIE, xPP. */
  const uint64_t irq_stack = 0x19aa;
  match &= same("mstatus (interrupt stack)", arch->csr.mstatus & irq_stack,
                ref->mstatus & irq_stack);
#define CHECK_CSR(field) match &= same(#field, arch->csr.field, ref->field)
  CHECK_CSR(fcsr);
  CHECK_CSR(minstret);
  CHECK_CSR(mie);
  CHECK_CSR(mideleg);
  CHECK_CSR(mepc);
  CHECK_CSR(mcause);
  CHECK_CSR(mtval);
  CHECK_CSR(sepc);
  CHECK_CSR(scause);
  CHECK_CSR(stval);
#undef CHECK_CSR
  return match;
}
