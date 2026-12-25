/*
 * SPDX-FileCopyrightText: 2026 ECOS Team <ecos-all@ict.ac.cn>
 *
 * SPDX-License-Identifier: MulanPSL-2.0
 */

#include "priv.h"

#include "cache.h"
#include "csr.h"
#include "priv-m/encoding.h"
#include "priv-m/masks.h"

void csr_init(CsrState *csr, word_t hart_id) {
  Assert(csr != NULL, "csr_init: missing CSR state");
  csr->mhartid = hart_id;
  csr->mstatus = MSTATUS_RESET;
}

void csr_write_tvec(CpuState *hart, const CsrDesc *csr, word_t value) {
  word_t *storage = csr_storage(&hart->arch.csr, csr);
  word_t mode = value & 3;
  if (mode > 1)
    mode = *storage & 3;
  *storage = (value & ~3ull) | mode;
}

void csr_write_envcfg(CpuState *hart, const CsrDesc *csr, word_t value) {
  const word_t previous = hart->arch.csr.menvcfg;
  /* CBIE=10 is reserved. Map it to the trapping encoding. */
  if ((value & ENVCFG_CBIE) == ENVCFG_CBIE_RESERVED)
    value &= ~ENVCFG_CBIE;
  csr_default_write(&hart->arch.csr, csr, value);
  if ((previous ^ hart->arch.csr.menvcfg) & ENVCFG_PBMT_MASK)
    riscv_flush_translations(hart);
}
