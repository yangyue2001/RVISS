/*
 * SPDX-FileCopyrightText: 2026 ECOS Team <ecos-all@ict.ac.cn>
 *
 * SPDX-License-Identifier: MulanPSL-2.0
 */

#include <device/intc/plic.h>

static Plic plic_singleton;
static bool plic_used;

static Plic* plic_alloc(void) {
  if (plic_used) return NULL;
  plic_used = true;
  memset(&plic_singleton, 0, sizeof(plic_singleton));
  return &plic_singleton;
}

static unsigned select_irq(const Plic* plic, unsigned context) {
  unsigned best = 0;
  const uint32_t candidates = plic->pending & plic->enable_bits[context];
  if (!candidates) return 0;
  for (unsigned id = 1; id < PLIC_NR_SOURCES; id++) {
    if ((candidates & (UINT32_C(1) << id)) &&
        plic->priority[id] > plic->priority[best])
      best = id;
  }
  return best;
}

bool plic_irq_level(const Plic* plic, unsigned context) {
  if (context >= PLIC_NR_CONTEXTS) return false;
  const unsigned id = select_irq(plic, context);
  return id != 0 && plic->priority[id] > plic->threshold[context];
}

static bool plic_accepts(size_t offset, size_t len) {
  if (len != 4 || (offset & 3) != 0) return false;
  if (offset < 4 * PLIC_NR_SOURCES || offset == 0x1000) return true;
  for (unsigned context = 0; context < PLIC_NR_CONTEXTS; context++) {
    if (offset == 0x2000 + context * 0x80 ||
        offset == 0x200000 + context * 0x1000 ||
        offset == 0x200004 + context * 0x1000)
      return true;
  }
  return false;
}

static bool plic_read(void* ctx, size_t offset, size_t len, uint8_t* dst) {
  Plic* plic = ctx;
  if (!plic_accepts(offset, len)) return false;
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
      const unsigned id = select_irq(plic, context); /* claim 忽略 threshold */
      if (id != 0) plic->pending &= ~(UINT32_C(1) << id);
      store_le_word(dst, len, id);
      return true;
    }
  }
  return false;
}

/* All read side effects are local to the register/FIFO state in this struct. */
static bool plic_peek(void* ctx, size_t offset, size_t len, uint8_t* dst) {
  Plic snapshot = *(const Plic*)ctx;
  return plic_read(&snapshot, offset, len, dst);
}

static bool plic_write(void* ctx, size_t offset, size_t len,
                       const uint8_t* src) {
  Plic* plic = ctx;
  if (!plic_accepts(offset, len)) return false;
  const uint32_t data = (uint32_t)load_le_word(src, len);
  if (offset < 4 * PLIC_NR_SOURCES) {
    if (offset != 0) plic->priority[offset / 4] = data & 7u;
  }
  for (unsigned context = 0; context < PLIC_NR_CONTEXTS; context++) {
    if (offset == 0x2000 + context * 0x80)
      plic->enable_bits[context] = data & UINT32_C(0xfffffffe);
    if (offset == 0x200000 + context * 0x1000)
      plic->threshold[context] = data & 7u;
    if (offset == 0x200004 + context * 0x1000 && data > 0 &&
        data < PLIC_NR_SOURCES) {
      const uint32_t bit = UINT32_C(1) << data;
      if (plic->enable_bits[context] & bit) plic->busy &= ~bit;
    }
  }
  return true;
}

static void plic_reset(void* ctx) {
  Plic* plic = ctx;
  Assert(plic != NULL, "PLIC 为空");
  memset(plic->priority, 0, sizeof(plic->priority));
  memset(plic->enable_bits, 0, sizeof(plic->enable_bits));
  memset(plic->threshold, 0, sizeof(plic->threshold));
  plic->pending = 0;
  plic->busy = 0;
}

MemObject plic_init(void) {
  Plic* plic = plic_alloc();
  Assert(plic != NULL, "PLIC 分配失败");
  plic_reset(plic);
  return (MemObject){
      .name = "plic",
      .ctx = plic,
      .read = plic_read,
      .peek = plic_peek,
      .write = plic_write,
  };
}

void plic_set_source(Plic* plic, unsigned source) {
  Assert(plic != NULL, "PLIC 为空");
  if (source == 0 || source >= PLIC_NR_SOURCES) return;
  const uint32_t bit = UINT32_C(1) << source;
  if (plic->busy & bit) return;
  plic->pending |= bit;
  plic->busy |= bit;
}
