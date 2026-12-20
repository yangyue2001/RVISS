/*
 * SPDX-FileCopyrightText: 2026 ECOS Team <ecos-all@ict.ac.cn>
 *
 * SPDX-License-Identifier: MulanPSL-2.0
 */

#ifndef RVISS_RISCV64_CSR_INTERNAL_H
#define RVISS_RISCV64_CSR_INTERNAL_H

#include <common.h>
#include <cpu/cpu.h>

/*
 * CSR permissions depend on address bits and an optional check callback.
 * Absent read/write callbacks use the default storage masks.
 */
typedef struct CsrDesc CsrDesc;

typedef bool (*CsrCheckFn)(const CpuState *hart, const CsrDesc *csr);
typedef word_t (*CsrReadFn)(CpuState *hart, const CsrDesc *csr);
typedef void (*CsrWriteFn)(CpuState *hart, const CsrDesc *csr, word_t value);
typedef void (*CsrInitFn)(CpuState *hart, const CsrDesc *csr);

/* Byte offset into hart->csr, or CSR_NO_FIELD for a CSR without storage. */
#define CSR_NO_FIELD ((size_t)-1)

struct CsrDesc {
  const char *name;
  uint16_t addr;
  bool rmw_from_storage; /* Set/clear the stored bits, not the read view. */
  size_t offset;
  word_t read_mask;
  word_t write_mask;
  CsrCheckFn check;
  CsrReadFn read;
  CsrWriteFn write;
  CsrInitFn init; /* NULL keeps the zero reset value. */
};

/* Callbacks can reuse the default masked write and shared M/S WARL rules. */
void csr_default_write(CpuState *hart, const CsrDesc *csr, word_t value);
void csr_write_cause(CpuState *hart, const CsrDesc *csr, word_t value,
                     word_t exc_mask, word_t intr_mask);

#endif /* RVISS_RISCV64_CSR_INTERNAL_H */
