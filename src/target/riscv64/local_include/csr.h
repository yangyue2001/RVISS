/*
 * SPDX-FileCopyrightText: 2026 ECOS Team <ecos-all@ict.ac.cn>
 *
 * SPDX-License-Identifier: MulanPSL-2.0
 */

#ifndef RVISS_RISCV64_CSR_H
#define RVISS_RISCV64_CSR_H

#include <common.h>
#include <cpu/cpu.h>
/*
 * CSR permissions depend on address bits and an optional check callback.
 * Absent read/write callbacks use the default storage masks.
 */
typedef struct CsrDesc CsrDesc;

typedef bool (*CsrCheckFn)(CpuState *hart, const CsrDesc *csr, bool write);
typedef word_t (*CsrReadFn)(CpuState *hart, const CsrDesc *csr);
typedef void (*CsrWriteFn)(CpuState *hart, const CsrDesc *csr, word_t value);
typedef void (*CsrInitFn)(CpuState *hart, const CsrDesc *csr);

/* Byte offset into hart->csr, or CSR_NO_FIELD for a CSR without storage. */
#define CSR_NO_FIELD ((size_t)-1)

struct CsrDesc {
  const char *name;
  word_t addr;
  size_t offset;
  word_t read_mask;
  word_t write_mask;
  CsrCheckFn check;
  CsrReadFn read;
  CsrWriteFn write;
  CsrInitFn
      init; /* NULL skips initialization and leaves the reset value zero. */
};

/* Check range, privilege in csr[9:8] and read-only encoding in csr[11:10]. */
bool csr_addr_legal(Priv privilege, word_t addr, bool write);
/* Look up without permission checks. Return NULL if unimplemented. */
const CsrDesc *csr_lookup(word_t addr);
/* Check implementation and hart state, excluding address privilege checks. */
const CsrDesc *csr_match(CpuState *hart, word_t addr, bool write);

word_t csr_desc_read(CpuState *hart, const CsrDesc *csr);
void csr_desc_write(CpuState *hart, const CsrDesc *csr, word_t value);

/* Callbacks can reuse the default masked write and shared M/S WARL rules. */
void csr_default_write(CpuState *hart, const CsrDesc *csr, word_t value);
void csr_write_tvec(CpuState *hart, const CsrDesc *csr, word_t value);
void csr_write_cause(CpuState *hart, const CsrDesc *csr, word_t value,
                     word_t exc_mask, word_t intr_mask);

/* Check encoding and implementation without reading the hart's CSRs. */
bool csr_accessible(Priv privilege, word_t addr, bool write);
/* Access one hart. False means illegal instruction; no write occurred. */
bool csr_read(CpuState *hart, word_t addr, word_t *val);
bool csr_write(CpuState *hart, word_t addr, word_t val);

/* Host reads bypass guest permissions but return architecturally visible
 * values. */
bool csr_peek(CpuState *hart, word_t addr, word_t *val);

/* Initialize implemented CSRs that have an init callback. */
void csr_init(CpuState *hart);

/* Clear mepc/sepc bit 0 on write so reads can use the stored value. */
#define CSR_EPC_MASK (~1ull)

#endif /* RVISS_RISCV64_CSR_H */
