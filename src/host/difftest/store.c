/*
 * SPDX-FileCopyrightText: 2026 ECOS Team <ecos-all@ict.ac.cn>
 *
 * SPDX-License-Identifier: MulanPSL-2.0
 */

#include "difftest.h"
#include <inttypes.h>
#include <memory/region.h>
#include <stdio.h>
#include <string.h>

typedef struct {
  uint64_t addr;
  size_t len;
  const uint8_t *bytes;
} Store;

/* A scalar may straddle two noncontiguous physical pages. */
typedef struct {
  Store span[2];
  size_t count;
} StoreLog;

static StoreLog dut, ref;
static const RefConfig *config;
static MemObject ram;

static void record(StoreLog *log, uint64_t addr, size_t len,
                   const uint8_t *bytes) {
  if (log->count < ARRLEN(log->span))
    log->span[log->count] = (Store){addr, len, bytes};
  ++log->count;
}

static bool write_ram(void *ctx, size_t offset, size_t len,
                      const uint8_t *src) {
  if (!ram.write(ctx, offset, len, src))
    return false;
  record(&dut, config->base + offset, len, config->ram + offset);
  return true;
}

static void wrap_ram(paddr_t base, MemObject *obj) {
  if (paddr_bits(base) == config->base && obj->write) {
    ram = *obj;
    obj->write = write_ram;
  }
}

static void ref_store(uint64_t addr, size_t len, const uint8_t *bytes) {
  record(&ref, addr, len, bytes);
}

RefStore difftest_store_init(const RefConfig *cfg) {
  config = cfg;
  dut.count = ref.count = 0;
  mem_region_wrap(PMA_MEMORY, wrap_ram);
  return ref_store;
}

/* Spike can split even a bare-mode store at a 4 KiB boundary. Join only
 * adjacent fragments of that store, never unrelated physical pages. */
static void join_split(StoreLog *log) {
  Store *head = &log->span[0], *tail = &log->span[1];
  if (log->count == 2 && tail->addr % 4096 == 0 &&
      head->addr + head->len == tail->addr &&
      head->bytes + head->len == tail->bytes) {
    head->len += tail->len;
    log->count = 1;
  }
}

static bool compare_stores(void) {
  if (dut.count != ref.count) {
    join_split(&dut);
    join_split(&ref);
  }
  if (dut.count > ARRLEN(dut.span) || ref.count > ARRLEN(ref.span)) {
    fprintf(stderr, "too many store spans: DUT=%zu REF=%zu\n", dut.count,
            ref.count);
    return false;
  }
  for (size_t i = 0; i < dut.count || i < ref.count; ++i) {
    const Store *a = &dut.span[i], *b = &ref.span[i];
    if (i >= dut.count || i >= ref.count) {
      const Store *extra = i >= dut.count ? b : a;
      fprintf(stderr, "unexpected %s store at 0x%" PRIx64 " (%zu bytes)\n",
              i >= dut.count ? "REF" : "DUT", extra->addr, extra->len);
      return false;
    }
    if (a->addr != b->addr || a->len != b->len) {
      fprintf(stderr,
              "store: DUT 0x%" PRIx64 " (%zu bytes), REF 0x%" PRIx64
              " (%zu bytes)\n",
              a->addr, a->len, b->addr, b->len);
      return false;
    }
    if (memcmp(a->bytes, b->bytes, a->len)) {
      size_t j = 0;
      while (a->bytes[j] == b->bytes[j])
        ++j;
      fprintf(stderr, "store at 0x%" PRIx64 ": DUT=0x%02x REF=0x%02x\n",
              a->addr + j, a->bytes[j], b->bytes[j]);
      return false;
    }
  }
  return true;
}

bool difftest_store_check(void) {
  if (!dut.count && !ref.count)
    return true;
  const bool ok = compare_stores();
  dut.count = ref.count = 0;
  return ok;
}
