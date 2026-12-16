/*
 * SPDX-FileCopyrightText: 2026 ECOS Team <ecos-all@ict.ac.cn>
 *
 * SPDX-License-Identifier: MulanPSL-2.0
 */

#include "priv-s.h"

#include <cpu/interrupt.h>

#define SCAUSE_EXC_MASK MEDELEG_READ_MASK
#define SCAUSE_INTR_MASK MIDELEG_READ_MASK

void csr_write_scause(CpuState* hart, const CsrDesc* csr, word_t value) {
  csr_write_cause(hart, csr, value, SCAUSE_EXC_MASK, SCAUSE_INTR_MASK);
}

/* 可见位还要看当前 mideleg，静态掩码只能给出上限。 */
word_t csr_read_sie(CpuState* hart, const CsrDesc* csr) {
  (void)csr;
  return hart->csr.mie & hart->csr.mideleg & SIE_MASK;
}

/* sie 是 mie 的委托视图。只改已经委托的 SSIE/STIE/SEIE。 */
void csr_write_sie(CpuState* hart, const CsrDesc* csr, word_t value) {
  (void)csr;
  const word_t mask = hart->csr.mideleg & SIE_MASK;
  hart->csr.mie = (hart->csr.mie & ~mask) | (value & mask);
}

/* 只有委托了才能看见。SEIP 使用可见值。 */
word_t csr_read_sip(CpuState* hart, const CsrDesc* csr) {
  (void)csr;
  return cpu_read_mip(hart) & hart->csr.mideleg & SIE_MASK;
}

void csr_write_sip(CpuState* hart, const CsrDesc* csr, word_t value) {
  const word_t mask = hart->csr.mideleg & MIP_SSIP;
  hart->csr.mip = (hart->csr.mip & ~mask) | (value & mask);
}

bool csr_check_satp(CpuState* hart, const CsrDesc* csr, bool write) {
  (void)csr;
  (void)write;
  return !(hart->priv == PRV_S && (hart->csr.mstatus & MSTATUS_TVM) != 0);
}

void csr_write_satp(CpuState* hart, const CsrDesc* csr, word_t value) {
  (void)csr;
  word_t mode = value & SATP64_MODE;
  if (mode != SATP64_MODE_BARE && mode != SATP64_MODE_SV39 &&
      mode != SATP64_MODE_SV48) {  // 暂时只支持39 48 对齐RTL 设计
    mode = hart->csr.satp & SATP64_MODE;
  }
  hart->csr.satp = mode | (value & (SATP64_ASID | SATP64_PPN));
}
