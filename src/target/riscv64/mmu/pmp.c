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

/* A pmpaddr write can also move the next TOR entry's lower bound, even
 * when the entry being written is OFF. Rebuild in CSR order on writes. */
void riscv_pmp_rebuild(PmpState *pmp) {
  Assert(pmp != NULL, "riscv_pmp_rebuild: missing PMP state");

  pmp->range_count = 0;
  for (unsigned i = 0; i < CPU_PMP_ENTRIES; i++) {
    uint8_t cfg = pmp->pmpcfg[i];
    unsigned mode = (cfg & PMP_AMATCH) >> PMP_AMATCH_SHIFT;
    if (mode == PMP_AMATCH_OFF)
      continue;

    uint64_t low = 0, high = 0;
    if (mode == PMP_AMATCH_TOR) {
      low = i == 0 ? 0 : (pmp->pmpaddr[i - 1] << 2);
      high = pmp->pmpaddr[i] << 2;
      if (low >= high)
        continue;
    } else if (mode == PMP_AMATCH_NA4) {
      low = pmp->pmpaddr[i] << 2;
      high = low + PMP_NA4_BYTES;
    } else {
      unsigned ones = (unsigned)__builtin_ctzll(~pmp->pmpaddr[i] |
                                                (UINT64_C(1) << PMP_ADDR_BITS));
      low = (pmp->pmpaddr[i] & ~((UINT64_C(1) << ones) - 1)) << 2;
      high = low + (UINT64_C(1) << (ones + 3));
    }
    pmp->ranges[pmp->range_count++] =
        (PmpRange){.low = low, .high = high, .cfg = cfg};
  }
}

bool riscv_pmp_check(const PmpState *pmp, paddr_t addr, size_t len,
                     unsigned permissions, Priv privilege) {
  Assert(pmp != NULL, "riscv_pmp_check: missing PMP state");
  Assert(permissions && !(permissions & ~(PMP_READ | PMP_WRITE | PMP_EXEC)),
         "invalid PMP permissions");
  if (!pmp_span_valid(addr, len))
    return false;

  const uint64_t addr_bits = paddr_bits(addr);
  const uint64_t end = addr_bits + len;
  for (unsigned i = 0; i < pmp->range_count; i++) {
    const PmpRange *range = &pmp->ranges[i];
    if (addr_bits >= range->high || end <= range->low)
      continue;
    if (addr_bits < range->low || end > range->high)
      return false;
    if (privilege == PRV_M && (range->cfg & PMP_LOCK) == 0)
      return true;
    return (range->cfg & permissions) == permissions;
  }
  return privilege == PRV_M;
}
