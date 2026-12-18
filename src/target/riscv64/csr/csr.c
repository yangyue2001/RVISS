/*
 * SPDX-FileCopyrightText: 2026 ECOS Team <ecos-all@ict.ac.cn>
 *
 * SPDX-License-Identifier: MulanPSL-2.0
 */

#include "csr.h"

#include <cpu/csr_list.h>

#include "priv-m/priv-m.h"
#include "priv-s/priv-s.h"
#include "priv-u/priv-u.h"
#include "zicntr/zicntr.h"

/*
 * One row per CSR. Without callbacks, reads apply read_mask to the
 * stored value (zero if absent) and writes update only write_mask bits.
 * Use callbacks for WARL rules, aliases and side effects that masks cannot
 * express.
 */

static word_t *csr_slot(CpuState *hart, const CsrDesc *csr) {
  Assert(csr->offset != CSR_NO_FIELD, "CSR %s has no storage", csr->name);
  return (word_t *)((unsigned char *)&hart->csr + csr->offset);
}

static inline word_t csr_default_read(CpuState *hart, const CsrDesc *csr) {
  if (csr->offset == CSR_NO_FIELD)
    return 0;
  return *csr_slot(hart, csr) & csr->read_mask;
}

void csr_default_write(CpuState *hart, const CsrDesc *csr, word_t value) {
  if (csr->offset == CSR_NO_FIELD)
    return;
  word_t *slot = csr_slot(hart, csr);
  *slot = (*slot & ~csr->write_mask) | (value & csr->write_mask);
}

static void csr_write_tvec(CpuState *hart, const CsrDesc *csr, word_t value) {
  word_t mode = value & 3;
  if (mode > 1)
    mode = *csr_slot(hart, csr) & 3;
  *csr_slot(hart, csr) = (value & ~3ull) | mode;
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
  *csr_slot(hart, csr) = (interrupt ? MCAUSE_INTERRUPT : 0) | code;
}

#define CSR_REG(name, ...) CSR(name, offsetof(CSR, name), __VA_ARGS__)
#define CSR(name, field, rmask, wmask, check, read, write, init)               \
  static const CsrDesc csr_desc_##name = {                                     \
      #name, CSR_##name, field, rmask, wmask, check, read, write, init};
#include "all.def"
#undef CSR

#define CSR(name, field, rmask, wmask, check, read, write, init)               \
  [CSR_##name] = &csr_desc_##name,
static const CsrDesc *const csr_map[4096] = {
#include "all.def"
};
#undef CSR
#undef CSR_REG

void csr_init(CpuState *hart) {
  Assert(hart != NULL, "csr_init: missing hart");
  for (word_t addr = 0; addr < ARRLEN(csr_map); addr++) {
    const CsrDesc *csr = csr_map[addr];
    if (csr != NULL && csr->init != NULL)
      csr->init(hart, csr);
  }
}

/* Check privilege in csr[9:8] and read-only encoding in csr[11:10]. */
static const CsrDesc *csr_lookup(Priv privilege, word_t addr, bool write) {
  if (addr >= ARRLEN(csr_map) || privilege < ((addr >> 8) & 3))
    return NULL;
  if (write && ((addr >> 10) & 3) == 3)
    return NULL;
  return csr_map[addr];
}

static const CsrDesc *csr_match(CpuState *hart, word_t addr, bool write) {
  Assert(hart != NULL, "csr_match: missing hart");
  const CsrDesc *csr = csr_lookup(hart->priv, addr, write);
  if (csr && csr->check && !csr->check(hart, csr, write))
    return NULL;
  return csr;
}

bool csr_accessible(Priv privilege, word_t addr, bool write) {
  return csr_lookup(privilege, addr, write) != NULL;
}

bool csr_read(CpuState *hart, word_t addr, word_t *val) {
  Assert(val != NULL, "csr_read: missing value output");
  const CsrDesc *csr = csr_match(hart, addr, false);
  if (!csr)
    return false;
  *val = csr->read ? csr->read(hart, csr) : csr_default_read(hart, csr);
  return true;
}

bool csr_write(CpuState *hart, word_t addr, word_t val) {
  const CsrDesc *csr = csr_match(hart, addr, true);
  if (!csr)
    return false;
  if (csr->write)
    csr->write(hart, csr, val);
  else
    csr_default_write(hart, csr, val);
  return true;
}
