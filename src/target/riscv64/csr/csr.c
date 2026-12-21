/*
 * SPDX-FileCopyrightText: 2026 ECOS Team <ecos-all@ict.ac.cn>
 *
 * SPDX-License-Identifier: MulanPSL-2.0
 */

#include "csr.h"

#include "internal.h"

static inline word_t csr_default_read(CpuState *hart, const CsrDesc *csr) {
  if (csr->offset == CSR_NO_FIELD)
    return 0;
  return *csr_storage(hart, csr) & csr->read_mask;
}

void csr_default_write(CpuState *hart, const CsrDesc *csr, word_t value) {
  if (csr->offset == CSR_NO_FIELD)
    return;
  word_t *storage = csr_storage(hart, csr);
  *storage = (*storage & ~csr->write_mask) | (value & csr->write_mask);
}

/* Check the entire operation before a read can have any side effects. */
static const CsrDesc *csr_lookup(const CpuState *hart, uint16_t addr,
                                 CsrOp op) {
  /* csr[9:8] encodes minimum privilege, csr[11:10] == 3 is read-only. */
  if (addr >= ARRLEN(csr_map) || hart->priv < ((addr >> 8) & 3))
    return NULL;
  if (op != kCsrRead && (addr >> 10) == 3)
    return NULL;
  const CsrDesc *csr = csr_map[addr];
  if (csr && csr->check && !csr->check(hart, csr))
    return NULL;
  return csr;
}

bool csr_access(CpuState *hart, uint16_t addr, CsrOp op, word_t src,
                word_t *old) {
  Assert(hart != NULL, "csr_access: missing hart");
  Assert(op == kCsrWrite || old != NULL, "csr_access: missing value output");
  Assert((unsigned)op <= kCsrClear, "invalid CSR operation");

  const CsrDesc *csr = csr_lookup(hart, addr, op);
  if (!csr)
    return false;

  word_t value = src;
  if (op != kCsrWrite) {
    *old = csr->read ? csr->read(hart, csr) : csr_default_read(hart, csr);
    if (op == kCsrRead)
      return true;
    if (op == kCsrSet || op == kCsrClear) {
      const word_t base =
          csr->rmw_from_storage ? *csr_storage(hart, csr) : *old;
      value = op == kCsrSet ? base | src : base & ~src;
    }
  }

  if (csr->write)
    csr->write(hart, csr, value);
  else
    csr_default_write(hart, csr, value);
  return true;
}
