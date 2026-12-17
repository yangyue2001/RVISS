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

void csr_write_tvec(CpuState *hart, const CsrDesc *csr, word_t value) {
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
  for (word_t addr = 0; addr < 4096; addr++) {
    const CsrDesc *csr = csr_map[addr];
    if (csr != NULL && csr->init != NULL)
      csr->init(hart, csr);
  }
}

bool csr_addr_legal(Priv privilege, word_t addr, bool write) {
  if (addr > 0xfff)
    return false;
  if (privilege < ((addr >> 8) & 3))
    return false;
  if (write && ((addr >> 10) & 3) == 3)
    return false;
  return true;
}

const CsrDesc *csr_lookup(word_t addr) {
  if (addr > 0xfff)
    return NULL;
  return csr_map[addr];
}

const CsrDesc *csr_match(CpuState *hart, word_t addr, bool write) {
  const CsrDesc *csr = csr_lookup(addr);
  if (!csr)
    return NULL;
  if (csr->check && !csr->check(hart, csr, write))
    return NULL;
  return csr;
}

word_t csr_desc_read(CpuState *hart, const CsrDesc *csr) {
  return csr->read ? csr->read(hart, csr) : csr_default_read(hart, csr);
}

void csr_desc_write(CpuState *hart, const CsrDesc *csr, word_t value) {
  if (csr->write)
    csr->write(hart, csr, value);
  else
    csr_default_write(hart, csr, value);
}

bool csr_accessible(Priv privilege, word_t addr, bool write) {
  if (!csr_addr_legal(privilege, addr, write))
    return false;
  return csr_lookup(addr) != NULL;
}

bool csr_read(CpuState *hart, word_t addr, word_t *val) {
  if (!csr_addr_legal(hart->priv, addr, false))
    return false;
  const CsrDesc *csr = csr_match(hart, addr, false);
  if (!csr)
    return false;
  *val = csr_desc_read(hart, csr);
  return true;
}

bool csr_write(CpuState *hart, word_t addr, word_t val) {
  if (!csr_addr_legal(hart->priv, addr, true))
    return false;
  const CsrDesc *csr = csr_match(hart, addr, true);
  if (!csr)
    return false;
  csr_desc_write(hart, csr, val);
  return true;
}

bool csr_peek(CpuState *hart, word_t addr, word_t *val) {
  const CsrDesc *csr = csr_lookup(addr);
  if (!csr)
    return false;
  *val = csr_desc_read(hart, csr);
  return true;
}
