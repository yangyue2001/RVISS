/*
 * SPDX-FileCopyrightText: 2026 ECOS Team <ecos-all@ict.ac.cn>
 *
 * SPDX-License-Identifier: MulanPSL-2.0
 */

#include "pmp.h"

/*
 * 16 entries, 4-byte granularity, OFF/TOR/NA4/NAPOT.
 * The lowest-numbered entry matching any byte wins. A partial match
 * fails even for M-mode with an unlocked entry. With PMP implemented,
 * unmatched accesses fail in S/U-mode and succeed in M-mode.
 */

enum { PMP_ADDR_BITS = 54, PMP_NA4_BYTES = 4, PMP_ADDR_CSR_COUNT = 64 };

_Static_assert(((UINT64_C(1) << PMP_ADDR_BITS) - 1) == PMPADDR_ADDR_RV64,
               "pmpaddr width");
_Static_assert((unsigned)CPU_PMP_ENTRIES <= (unsigned)PMP_ADDR_CSR_COUNT,
               "PMP entry count");

static unsigned pmp_permission(MemAccessType type) {
  if (type == kMemIFetch)
    return PMP_EXEC;
  return mem_access_is_write(type) ? PMP_WRITE : PMP_READ;
}

bool riscv_pmp_check(const CpuState *hart, paddr_t addr, size_t len,
                     MemAccessType type, Priv privilege) {
  const uint64_t addr_bits = paddr_bits(addr);
  if (hart == NULL || len == 0 || addr_bits > UINT64_MAX - (len - 1))
    return false;
  if (hart->pmp_count == 0)
    return true;
  const uint64_t end = addr_bits + len;
  for (unsigned i = 0; i < hart->pmp_count; i++) {
    uint8_t cfg = hart->csr.pmpcfg[i];
    unsigned mode = (cfg & PMP_AMATCH) >> PMP_AMATCH_SHIFT;
    if (mode == PMP_AMATCH_OFF)
      continue;

    uint64_t low = 0, high = 0;
    if (mode == PMP_AMATCH_TOR) {
      low = i == 0 ? 0 : (hart->csr.pmpaddr[i - 1] << 2);
      high = hart->csr.pmpaddr[i] << 2;
      if (low >= high)
        continue;
    } else if (mode == PMP_AMATCH_NA4) {
      low = hart->csr.pmpaddr[i] << 2;
      high = low + PMP_NA4_BYTES;
    } else {
      unsigned ones = (unsigned)__builtin_ctzll(~hart->csr.pmpaddr[i] |
                                                (UINT64_C(1) << PMP_ADDR_BITS));
      low = (hart->csr.pmpaddr[i] & ~((UINT64_C(1) << ones) - 1)) << 2;
      high = low + (UINT64_C(1) << (ones + 3));
    }
    if (addr_bits >= high || end <= low)
      continue;
    if (addr_bits < low || end > high)
      return false;
    if (privilege == PRV_M && (cfg & PMP_LOCK) == 0)
      return true;
    return (cfg & pmp_permission(type)) != 0;
  }
  return privilege == PRV_M;
}
