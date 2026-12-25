/*
 * SPDX-FileCopyrightText: 2026 ECOS Team <ecos-all@ict.ac.cn>
 *
 * SPDX-License-Identifier: MulanPSL-2.0
 */

#include "pmp.h"
#include <autoconf.h>

/*
 * The lowest-numbered entry matching any byte wins. A partial match
 * fails even for M-mode with an unlocked entry. With PMP implemented,
 * unmatched accesses fail in S/U-mode and succeed in M-mode.
 */

enum { PMP_ADDR_CSR_COUNT = 64 };

_Static_assert(CONFIG_RV_PMP_GRANULARITY >= PMP_NA4_BYTES &&
                   (CONFIG_RV_PMP_GRANULARITY &
                    (CONFIG_RV_PMP_GRANULARITY - 1)) == 0,
               "PMP granularity must be at least 4 bytes and a power of two");
_Static_assert((CONFIG_RV_PMP_GRANULARITY >> PMPADDR_SHIFT) <=
                   PMPADDR_ADDR_RV64,
               "PMP granularity must be discoverable through pmpaddr");
_Static_assert((unsigned)CPU_PMP_ENTRIES <= (unsigned)PMP_ADDR_CSR_COUNT,
               "PMP entry count");

/* A pmpaddr write can also move the next TOR entry's lower bound, even
 * when the entry being written is OFF. Rebuild in CSR order on writes. */
void riscv_pmp_rebuild(const PmpState *pmp, PmpTable *table) {
  Assert(pmp != NULL && table != NULL, "riscv_pmp_rebuild: missing PMP state");

  table->range_count = 0;
  for (unsigned i = 0; i < CPU_PMP_ENTRIES; i++) {
    uint8_t cfg = pmp->pmpcfg[i];
    unsigned mode = cfg & PMP_AMATCH;
    if (mode == PMP_AMATCH_OFF)
      continue;

    const word_t addr = pmpaddr_view(pmp->pmpaddr[i], cfg);
    uint64_t low = 0, high = 0;
    if (mode == PMP_AMATCH_TOR) {
      /* The lower bound uses TOR alignment regardless of the prior mode. */
      if (i != 0)
        low = pmpaddr_view(pmp->pmpaddr[i - 1], PMP_AMATCH_TOR)
              << PMPADDR_SHIFT;
      high = addr << PMPADDR_SHIFT;
      if (low >= high)
        continue;
    } else {
      /* NAPOT starts at 8 bytes and doubles for each trailing one.
       * pmpaddr is 54 bits, so ~addr is always nonzero. */
      uint64_t size = PMP_NA4_BYTES;
      if (mode == PMP_AMATCH_NAPOT)
        size <<= 1 + __builtin_ctzll(~addr);
      low = (addr << PMPADDR_SHIFT) & ~(size - 1);
      high = low + size;
    }
    table->ranges[table->range_count++] =
        (PmpRange){.low = low, .high = high, .cfg = cfg};
  }
}

bool riscv_pmp_check(const PmpTable *pmp, paddr_t addr, size_t len,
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
