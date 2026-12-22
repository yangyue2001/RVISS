/*
 * SPDX-FileCopyrightText: 2026 ECOS Team <ecos-all@ict.ac.cn>
 *
 * SPDX-License-Identifier: MulanPSL-2.0
 */

#include "difftest.h"
#include <inttypes.h>
#include <machine/board.h>
#include <memory/region.h>
#include <stdio.h>
#include <string.h>

typedef struct {
  paddr_t base;
  MemObject device;
} Mapping;

static Mapping maps[MACHINE_NODE_MAX];
static size_t nr_maps;

/* PMA allows at most one aligned scalar device transfer per event. */
static struct {
  uint64_t addr;
  size_t len;
  uint8_t bytes[sizeof(word_t)];
  bool write, success, consumed, mismatch;
} txn;

static bool record(const Mapping *map, size_t offset, size_t len, bool write,
                   const uint8_t *data, bool success) {
  if (txn.len || !len || len > sizeof(txn.bytes)) {
    fprintf(stderr,
            "unexpected DUT MMIO transfer: %zu bytes at " FMT_PADDR "\n", len,
            paddr_bits(map->base) + offset);
    txn.mismatch = true;
    return success;
  }
  txn.addr = paddr_bits(map->base) + offset;
  txn.len = len;
  txn.write = write;
  txn.success = success;
  if (write || success)
    memcpy(txn.bytes, data, len);
  return success;
}

static bool read_device(void *ctx, size_t offset, size_t len, uint8_t *dst) {
  const Mapping *map = ctx;
  const MemObject *dev = &map->device;
  const bool ok = dev->read(dev->ctx, offset, len, dst);
  return record(map, offset, len, false, dst, ok);
}

static bool write_device(void *ctx, size_t offset, size_t len,
                         const uint8_t *src) {
  const Mapping *map = ctx;
  const MemObject *dev = &map->device;
  const bool ok = dev->write(dev->ctx, offset, len, src);
  return record(map, offset, len, true, src, ok);
}

static bool peek_device(void *ctx, size_t offset, size_t len, uint8_t *dst) {
  const Mapping *map = ctx;
  const MemObject *dev = &map->device;
  return dev->peek(dev->ctx, offset, len, dst);
}

static void wrap_device(paddr_t base, MemObject *obj) {
  Assert(nr_maps < MACHINE_NODE_MAX, "too many MMIO devices");
  Mapping *map = &maps[nr_maps++];
  *map = (Mapping){.base = base, .device = *obj};
  obj->ctx = map;
  if (obj->read)
    obj->read = read_device;
  if (obj->write)
    obj->write = write_device;
  if (obj->peek)
    obj->peek = peek_device;
}

static bool match_request(uint64_t addr, size_t len, bool write) {
  if (!txn.len || txn.consumed) {
    /* Spike also calls MMIO for unmapped addresses. These simply fault. */
    const MemRegion *region = mem_region_find(paddr_from_bits(addr), len);
    if (txn.consumed || (region && region->pma == PMA_MMIO)) {
      fprintf(stderr, "unexpected REF MMIO %s at 0x%" PRIx64 " (%zu bytes)\n",
              write ? "store" : "load", addr, len);
      txn.mismatch = true;
    }
    return false;
  }
  txn.consumed = true;
  if (txn.addr != addr || txn.len != len || txn.write != write) {
    fprintf(stderr,
            "MMIO: DUT %s at 0x%" PRIx64 " (%zu bytes), "
            "REF %s at 0x%" PRIx64 " (%zu bytes)\n",
            txn.write ? "store" : "load", txn.addr, txn.len,
            write ? "store" : "load", addr, len);
    txn.mismatch = true;
    return false;
  }
  return true;
}

static bool replay_load(uint64_t addr, size_t len, uint8_t *dst) {
  if (!match_request(addr, len, false) || !txn.success)
    return false;
  memcpy(dst, txn.bytes, len);
  return true;
}

static bool replay_store(uint64_t addr, size_t len, const uint8_t *src) {
  if (!match_request(addr, len, true))
    return false;
  if (memcmp(txn.bytes, src, len)) {
    fprintf(stderr,
            "MMIO store at 0x%" PRIx64 ": DUT=0x%" PRIx64 " REF=0x%" PRIx64
            "\n",
            addr, load_le_word(txn.bytes, len), load_le_word(src, len));
    txn.mismatch = true;
    return false;
  }
  return txn.success;
}

RefMmio difftest_mmio_init(void) {
  nr_maps = 0;
  memset(&txn, 0, sizeof(txn));
  mem_region_wrap(PMA_MMIO, wrap_device);
  return (RefMmio){.load = replay_load, .store = replay_store};
}

bool difftest_mmio_check(void) {
  if (!txn.len && !txn.mismatch)
    return true;
  if (txn.len && !txn.consumed) {
    fprintf(stderr, "missing REF MMIO %s at 0x%" PRIx64 " (%zu bytes)\n",
            txn.write ? "store" : "load", txn.addr, txn.len);
    txn.mismatch = true;
  }
  const bool ok = !txn.mismatch;
  memset(&txn, 0, sizeof(txn));
  return ok;
}
