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

typedef bool (*CsrCheckFn)(const CpuState *hart, const CsrDesc *csr);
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

/* Callbacks can reuse the default masked write and shared M/S WARL rules. */
void csr_default_write(CpuState *hart, const CsrDesc *csr, word_t value);
void csr_write_cause(CpuState *hart, const CsrDesc *csr, word_t value,
                     word_t exc_mask, word_t intr_mask);

typedef enum {
  kCsrRead,
  kCsrWrite,
  kCsrSwap,
  kCsrSet,
  kCsrClear,
} CsrOp;

/* Only kCsrWrite skips the read and permits a NULL old value.
 * An illegal access returns false before any read or write side effects. */
bool csr_access(CpuState *hart, uint16_t addr, CsrOp op, word_t src,
                word_t *old);

/* Initialize implemented CSRs that have an init callback. */
void csr_init(CpuState *hart);

/* Clear mepc/sepc bit 0 on write so reads can use the stored value. */
#define CSR_EPC_MASK (~1ull)

#endif /* RVISS_RISCV64_CSR_H */
