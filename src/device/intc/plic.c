/*
 * SPDX-FileCopyrightText: 2026 ECOS Team <ecos-all@ict.ac.cn>
 *
 * SPDX-License-Identifier: MulanPSL-2.0
 */

#include <device/intc/plic.h>

_Static_assert(PLIC_NR_SOURCES <= 32,
               "PLIC source IDs must fit the 32-bit interrupt bitmaps");

static unsigned select_irq(const Plic *plic, unsigned context) {
  unsigned best = 0;
  uint32_t candidates = plic->pending & plic->enable_bits[context];
  /* Visit pending IDs in ascending order so ties favor the lowest ID. */
  while (candidates) {
    const unsigned id = __builtin_ctz(candidates);
    candidates &= candidates - 1;
    if (plic->priority[id] > plic->priority[best])
      best = id;
  }
  return best;
}

bool plic_irq_level(const Plic *plic, unsigned context) {
  Assert(plic != NULL, "null PLIC");
  Assert(context < PLIC_NR_CONTEXTS, "invalid PLIC context %u", context);
  const unsigned id = select_irq(plic, context);
  return id != 0 && plic->priority[id] > plic->threshold[context];
}

/* Register offsets relative to the board's PLIC base, in bytes. */
typedef enum {
  PLIC_PRIORITY = 0x000000,
  PLIC_PENDING = 0x001000,
  PLIC_ENABLE = 0x002000,
  PLIC_THRESHOLD = 0x200000,
  PLIC_CLAIM_COMPLETE = 0x200004,
} PlicRegister;

enum {
  PLIC_ENABLE_STRIDE = 0x80,
  PLIC_CONTEXT_STRIDE = 0x1000,
  PLIC_PRIORITY_MASK = 0x7,
};

typedef struct {
  PlicRegister reg;
  unsigned index; /* Source for priority, context for enable/threshold/claim. */
} PlicAccess;

static bool plic_decode(size_t offset, size_t len, PlicAccess *access) {
  if (len != sizeof(uint32_t) || offset % sizeof(uint32_t))
    return false;
  if (offset < PLIC_PRIORITY + PLIC_NR_SOURCES * sizeof(uint32_t)) {
    *access = (PlicAccess){PLIC_PRIORITY, offset / sizeof(uint32_t)};
    return true;
  }
  if (offset == PLIC_PENDING) {
    *access = (PlicAccess){PLIC_PENDING, 0};
    return true;
  }
  for (unsigned ctx = 0; ctx < PLIC_NR_CONTEXTS; ctx++) {
    if (offset == PLIC_ENABLE + ctx * PLIC_ENABLE_STRIDE)
      *access = (PlicAccess){PLIC_ENABLE, ctx};
    else if (offset == PLIC_THRESHOLD + ctx * PLIC_CONTEXT_STRIDE)
      *access = (PlicAccess){PLIC_THRESHOLD, ctx};
    else if (offset == PLIC_CLAIM_COMPLETE + ctx * PLIC_CONTEXT_STRIDE)
      *access = (PlicAccess){PLIC_CLAIM_COMPLETE, ctx};
    else
      continue;
    return true;
  }
  return false;
}

static bool plic_read(void *ctx, size_t offset, size_t len, uint8_t *dst) {
  Plic *plic = ctx;
  PlicAccess access;
  if (!plic_decode(offset, len, &access))
    return false;

  uint32_t data;
  switch (access.reg) {
  case PLIC_PRIORITY:
    data = plic->priority[access.index];
    break;
  case PLIC_PENDING:
    data = plic->pending;
    break;
  case PLIC_ENABLE:
    data = plic->enable_bits[access.index];
    break;
  case PLIC_THRESHOLD:
    data = plic->threshold[access.index];
    break;
  case PLIC_CLAIM_COMPLETE:
    /* Claims ignore the threshold and consume only the selected request. */
    data = select_irq(plic, access.index);
    if (data != 0)
      plic->pending &= ~(UINT32_C(1) << data);
    break;
  default:
    panic("unknown decoded PLIC register %#x", (unsigned)access.reg);
  }
  store_le_word(dst, len, data);
  return true;
}

/* Debug reads must not claim a pending interrupt. */
static bool plic_peek(void *ctx, size_t offset, size_t len, uint8_t *dst) {
  Plic snapshot = *(const Plic *)ctx;
  return plic_read(&snapshot, offset, len, dst);
}

static bool plic_write(void *ctx, size_t offset, size_t len,
                       const uint8_t *src) {
  Plic *plic = ctx;
  PlicAccess access;
  if (!plic_decode(offset, len, &access))
    return false;

  const uint32_t data = (uint32_t)load_le_word(src, len);
  switch (access.reg) {
  case PLIC_PRIORITY:
    if (access.index != 0)
      plic->priority[access.index] = data & PLIC_PRIORITY_MASK;
    break;
  case PLIC_PENDING:
    break; /* Read-only. */
  case PLIC_ENABLE:
    plic->enable_bits[access.index] = data & ~UINT32_C(1); /* Reserved ID 0. */
    break;
  case PLIC_THRESHOLD:
    plic->threshold[access.index] = data & PLIC_PRIORITY_MASK;
    break;
  case PLIC_CLAIM_COMPLETE:
    if (data > 0 && data < PLIC_NR_SOURCES) {
      const uint32_t bit = UINT32_C(1) << data;
      if (plic->enable_bits[access.index] & bit)
        plic->busy &= ~bit;
    }
    break;
  }
  return true;
}

MemObject plic_init(Plic *plic) {
  Assert(plic != NULL, "null PLIC");
  *plic = (Plic){0};
  return (MemObject){
      .name = "plic",
      .ctx = plic,
      .read = plic_read,
      .peek = plic_peek,
      .write = plic_write,
  };
}

void plic_set_source(Plic *plic, unsigned source) {
  Assert(plic != NULL, "null PLIC");
  Assert(source > 0 && source < PLIC_NR_SOURCES, "invalid PLIC source %u",
         source);
  const uint32_t bit = UINT32_C(1) << source;
  if (plic->busy & bit)
    return;
  plic->pending |= bit;
  plic->busy |= bit;
}
