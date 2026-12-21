/*
 * SPDX-FileCopyrightText: 2026 ECOS Team <ecos-all@ict.ac.cn>
 *
 * SPDX-License-Identifier: MulanPSL-2.0
 */

#include "internal.h"

#include <autoconf.h>

/* all.def uses these masks and callbacks to initialize csr_map. */
#include "f/f.h"           // IWYU pragma: keep
#include "priv-m/masks.h"  // IWYU pragma: keep
#include "priv-m/priv-m.h" // IWYU pragma: keep
#include "priv-s/masks.h"  // IWYU pragma: keep
#include "priv-s/priv-s.h" // IWYU pragma: keep
#include "priv.h"          // IWYU pragma: keep
#ifdef CONFIG_RV_PMP
#include "pmp/pmp.h" // IWYU pragma: keep
#endif
#ifdef CONFIG_RV_SSCOFPMF
#include "sscofpmf/sscofpmf.h" // IWYU pragma: keep
#endif
#ifdef CONFIG_RV_SSTC
#include "sstc/sstc.h" // IWYU pragma: keep
#endif
#ifdef CONFIG_RV_ZICNTR
#include "zicntr/zicntr.h" // IWYU pragma: keep
#endif
#ifdef CONFIG_RV_ZIHPM
#include "zihpm/zihpm.h" // IWYU pragma: keep
#endif

/* Compile only: duplicate case labels are errors even for disabled extensions.
 * An indexed initializer alone can silently replace an earlier entry. */
static __attribute__((unused)) void check_csr_addresses(unsigned addr) {
  switch (addr) {
#define CSR_ADDR_ONLY
#define CSR(id, number, ...)                                                   \
  case number:                                                                 \
    break;
#include "all.def"
#undef CSR
#undef CSR_ADDR_ONLY
  }
}

#define CSR(id, number, ...)                                                   \
  [number] = &(const CsrDesc){.name = #id, .addr = number, __VA_ARGS__},

const CsrDesc *const csr_map[] = {
#include "all.def"
};
#undef CSR
