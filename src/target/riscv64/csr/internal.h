/*
 * SPDX-FileCopyrightText: 2026 ECOS Team <ecos-all@ict.ac.cn>
 *
 * SPDX-License-Identifier: MulanPSL-2.0
 */

#ifndef RVISS_RISCV64_CSR_INTERNAL_H
#define RVISS_RISCV64_CSR_INTERNAL_H

#include <common.h>
#include <cpu/cpu.h>

typedef struct CsrDesc CsrDesc;

/* Additional permissions beyond those encoded by the CSR address. */
typedef bool (*CsrCheckFn)(const CpuArchState *arch, const CsrDesc *csr);

/* Reads return the architectural value. Writes apply the CSR's field rules
 * and side effects. Each callback replaces the corresponding masked default. */
typedef word_t (*CsrReadFn)(const CpuState *hart, const CsrDesc *csr);
typedef void (*CsrWriteFn)(CpuState *hart, const CsrDesc *csr, word_t value);

/* No directly mapped word in CsrState (e.g. frm is part of fcsr). */
#define CSR_NO_FIELD ((size_t)-1)

struct CsrDesc {
  const char *name;
  uint16_t addr;
  bool rmw_from_storage; /* Use storage as the set/clear base only. */
  size_t offset;         /* Byte offset into CsrState, or CSR_NO_FIELD. */
  word_t read_mask;
  word_t write_mask;
  CsrCheckFn check;
  CsrReadFn read;
  CsrWriteFn write;
};

extern const CsrDesc *const csr_map[4096];

/* Raw backing word, shared by aliases. No masks or read callbacks apply. */
static inline word_t *csr_storage(CsrState *state, const CsrDesc *csr) {
  Assert(csr->offset != CSR_NO_FIELD, "CSR %s has no backing word", csr->name);
  return (word_t *)((unsigned char *)state + csr->offset);
}

static inline word_t csr_stored_value(const CsrState *state,
                                      const CsrDesc *csr) {
  Assert(csr->offset != CSR_NO_FIELD, "CSR %s has no backing word", csr->name);
  return *(const word_t *)((const unsigned char *)state + csr->offset);
}

/* Callbacks can reuse the default masked write. */
void csr_default_write(CsrState *state, const CsrDesc *csr, word_t value);

#endif /* RVISS_RISCV64_CSR_INTERNAL_H */
