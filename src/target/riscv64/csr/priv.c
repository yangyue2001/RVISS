/*
 * SPDX-FileCopyrightText: 2026 ECOS Team <ecos-all@ict.ac.cn>
 *
 * SPDX-License-Identifier: MulanPSL-2.0
 */

#include "priv.h"

#include "csr.h"
#include "priv-m/encoding.h"
#include "priv-m/masks.h"

void csr_init(CpuState *hart, word_t hart_id) {
  Assert(hart != NULL, "csr_init: missing hart");
  hart->csr.mhartid = hart_id;
  hart->csr.mstatus = MSTATUS_RESET;
}

void csr_write_tvec(CpuState *hart, const CsrDesc *csr, word_t value) {
  word_t *storage = csr_storage(hart, csr);
  word_t mode = value & 3;
  if (mode > 1)
    mode = *storage & 3;
  *storage = (value & ~3ull) | mode;
}

/* The cause is an encoding, not a bit set. Invalid values preserve both fields
 * without trapping. */
void csr_write_cause(CpuState *hart, const CsrDesc *csr, word_t value,
                     word_t exc_mask, word_t intr_mask) {
  const bool interrupt = (value & MCAUSE_INTERRUPT) != 0;
  const word_t code = value & MCAUSE_CODE;
  const word_t mask = interrupt ? intr_mask : exc_mask;
  if (code >= 64 || ((mask >> code) & 1) == 0)
    return;
  *csr_storage(hart, csr) = value;
}

void csr_write_envcfg(CpuState *hart, const CsrDesc *csr, word_t value) {
  /* CBIE=10 is reserved. Map it to the trapping encoding. */
  if ((value & ENVCFG_CBIE) == ENVCFG_CBIE_RESERVED)
    value &= ~ENVCFG_CBIE;
  csr_default_write(hart, csr, value);
}
