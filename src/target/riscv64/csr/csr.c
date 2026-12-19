/*
 * SPDX-FileCopyrightText: 2026 ECOS Team <ecos-all@ict.ac.cn>
 *
 * SPDX-License-Identifier: MulanPSL-2.0
 */

#include "csr.h"

#include <autoconf.h>

#include "addr.h"
#include "internal.h"

/* all.def uses these masks and callbacks to initialize csr_map. */
#include "priv-m/priv-m.h" // IWYU pragma: keep
#include "priv-s/priv-s.h" // IWYU pragma: keep
#include "priv-u/priv-u.h" // IWYU pragma: keep
#ifdef CONFIG_RV_ZICNTR
#include "zicntr/zicntr.h" // IWYU pragma: keep
#endif
#ifdef CONFIG_RV_ZIHPM
#include "zihpm/zihpm.h" // IWYU pragma: keep
#endif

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

#define CSR_RW(name) CSR_MASKED(name, ~0ull)
#define CSR_MASKED(name, mask) CSR_REG(name, mask, mask, NULL, NULL, NULL, NULL)
#define CSR_REG(name, ...) CSR_ALIAS(name, name, __VA_ARGS__)
#define CSR_ALIAS(name, field, ...)                                            \
  CSR(name, offsetof(CsrState, field), __VA_ARGS__)
#define CSR_RAZ_WI(name) CSR(name, CSR_NO_FIELD, 0, 0, NULL, NULL, NULL, NULL)
#define CSR(id, field, rmask, wmask, check_fn, read_fn, write_fn, init_fn)     \
  [CSR_##id] = &(const CsrDesc){                                               \
      .name = #id,                                                             \
      .addr = CSR_##id,                                                        \
      .offset = field,                                                         \
      .read_mask = rmask,                                                      \
      .write_mask = wmask,                                                     \
      .check = check_fn,                                                       \
      .read = read_fn,                                                         \
      .write = write_fn,                                                       \
      .init = init_fn,                                                         \
  },

static const CsrDesc *const csr_map[4096] = {
#include "all.def"
};
#undef CSR
#undef CSR_RAZ_WI
#undef CSR_ALIAS
#undef CSR_REG
#undef CSR_MASKED
#undef CSR_RW

void csr_init(CpuState *hart) {
  Assert(hart != NULL, "csr_init: missing hart");
  for (word_t addr = 0; addr < ARRLEN(csr_map); addr++) {
    const CsrDesc *csr = csr_map[addr];
    if (csr != NULL && csr->init != NULL)
      csr->init(hart, csr);
  }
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
      /* External SEIP is visible to rd but never latched by a set/clear. */
      const word_t base = addr == CSR_mip ? hart->csr.mip : *old;
      value = op == kCsrSet ? base | src : base & ~src;
    }
  }

  if (csr->write)
    csr->write(hart, csr, value);
  else
    csr_default_write(hart, csr, value);
  return true;
}
