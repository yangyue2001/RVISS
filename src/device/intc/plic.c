/*
 * SPDX-FileCopyrightText: 2026 ECOS Team <ecos-all@ict.ac.cn>
 *
 * SPDX-License-Identifier: MulanPSL-2.0
 */

#include <device/intc/plic.h>

static unsigned select_irq(const Plic *plic, unsigned context) {
  unsigned best = 0;
  const uint32_t candidates = plic->pending & plic->enable_bits[context];
  if (!candidates)
    return 0;
  for (unsigned id = 1; id < PLIC_NR_SOURCES; id++) {
    if ((candidates & (UINT32_C(1) << id)) &&
        plic->priority[id] > plic->priority[best])
      best = id;
  }
  return best;
}

bool plic_irq_level(const Plic *plic, unsigned context) {
  if (context >= PLIC_NR_CONTEXTS)
    return false;
  const unsigned id = select_irq(plic, context);
  return id != 0 && plic->priority[id] > plic->threshold[context];
}

static bool plic_accepts(size_t offset, size_t len) {
  if (len != 4 || (offset & 3) != 0)
    return false;
  if (offset < 4 * PLIC_NR_SOURCES || offset == 0x1000)
    return true;
  for (unsigned context = 0; context < PLIC_NR_CONTEXTS; context++) {
    if (offset == 0x2000 + context * 0x80 ||
        offset == 0x200000 + context * 0x1000 ||
        offset == 0x200004 + context * 0x1000)
      return true;
  }
  return false;
}

static bool plic_read(void *ctx, size_t offset, size_t len, uint8_t *dst) {
  Plic *plic = ctx;
  if (!plic_accepts(offset, len))
    return false;
  if (offset < 4 * PLIC_NR_SOURCES) {
    store_le_word(dst, len, plic->priority[offset / 4]);
    return true;
  }
  if (offset == 0x1000) {
    store_le_word(dst, len, plic->pending);
    return true;
  }
  for (unsigned context = 0; context < PLIC_NR_CONTEXTS; context++) {
    if (offset == 0x2000 + context * 0x80) {
      store_le_word(dst, len, plic->enable_bits[context]);
      return true;
    }
    if (offset == 0x200000 + context * 0x1000) {
      store_le_word(dst, len, plic->threshold[context]);
      return true;
    }
    if (offset == 0x200004 + context * 0x1000) {
      const unsigned id =
          select_irq(plic, context); /* Claims ignore the threshold. */
      if (id != 0)
        plic->pending &= ~(UINT32_C(1) << id);
      store_le_word(dst, len, id);
      return true;
    }
  }
  return false;
}

/* All read side effects are local to the register/FIFO state in this struct. */
static bool plic_peek(void *ctx, size_t offset, size_t len, uint8_t *dst) {
  Plic snapshot = *(const Plic *)ctx;
  return plic_read(&snapshot, offset, len, dst);
}

static bool plic_write(void *ctx, size_t offset, size_t len,
                       const uint8_t *src) {
  Plic *plic = ctx;
  if (!plic_accepts(offset, len))
    return false;
  const uint32_t data = (uint32_t)load_le_word(src, len);
  if (offset < 4 * PLIC_NR_SOURCES) {
    if (offset != 0)
      plic->priority[offset / 4] = data & 7u;
  }
  for (unsigned context = 0; context < PLIC_NR_CONTEXTS; context++) {
    if (offset == 0x2000 + context * 0x80)
      plic->enable_bits[context] = data & UINT32_C(0xfffffffe);
    if (offset == 0x200000 + context * 0x1000)
      plic->threshold[context] = data & 7u;
    if (offset == 0x200004 + context * 0x1000 && data > 0 &&
        data < PLIC_NR_SOURCES) {
      const uint32_t bit = UINT32_C(1) << data;
      if (plic->enable_bits[context] & bit)
        plic->busy &= ~bit;
    }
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
  if (source == 0 || source >= PLIC_NR_SOURCES)
    return;
  const uint32_t bit = UINT32_C(1) << source;
  if (plic->busy & bit)
    return;
  plic->pending |= bit;
  plic->busy |= bit;
}
