/*
 * SPDX-FileCopyrightText: 2026 ECOS Team <ecos-all@ict.ac.cn>
 *
 * SPDX-License-Identifier: MulanPSL-2.0
 */

#include "csr.h"

#include "internal.h"

static inline word_t csr_default_read(const CsrState *state,
                                      const CsrDesc *csr) {
  if (csr->offset == CSR_NO_FIELD)
    return 0;
  return csr_stored_value(state, csr) & csr->read_mask;
}

void csr_default_write(CsrState *state, const CsrDesc *csr, word_t value) {
  if (csr->offset == CSR_NO_FIELD)
    return;
  word_t *storage = csr_storage(state, csr);
  *storage = (*storage & ~csr->write_mask) | (value & csr->write_mask);
}

/* Check the entire operation before publishing the read value. */
static const CsrDesc *csr_lookup(const CpuArchState *arch, uint16_t addr,
                                 CsrOp op) {
  /* csr[9:8] encodes minimum privilege, csr[11:10] == 3 is read-only. */
  if (addr >= ARRLEN(csr_map) || arch->priv < ((addr >> 8) & 3))
    return NULL;
  if (op != kCsrRead && (addr >> 10) == 3)
    return NULL;
  const CsrDesc *csr = csr_map[addr];
  if (csr && csr->check && !csr->check(arch, csr))
    return NULL;
  return csr;
}

bool csr_access(CpuState *hart, uint16_t addr, CsrOp op, word_t src,
                word_t *old) {
  Assert(hart != NULL, "csr_access: missing hart");
  Assert(op == kCsrWrite || old != NULL, "csr_access: missing value output");
  Assert((unsigned)op <= kCsrClear, "invalid CSR operation");

  const CsrDesc *csr = csr_lookup(&hart->arch, addr, op);
  if (!csr)
    return false;

  CsrState *state = &hart->arch.csr;
  word_t value = src;
  if (op != kCsrWrite) {
    *old = csr->read ? csr->read(hart, csr) : csr_default_read(state, csr);
    if (op == kCsrRead)
      return true;
    if (op == kCsrSet || op == kCsrClear) {
      const word_t base =
          csr->rmw_from_storage ? csr_stored_value(state, csr) : *old;
      value = op == kCsrSet ? base | src : base & ~src;
    }
  }

  if (csr->write)
    csr->write(hart, csr, value);
  else
    csr_default_write(state, csr, value);
  return true;
}
