/*
 * SPDX-FileCopyrightText: 2026 ECOS Team <ecos-all@ict.ac.cn>
 *
 * SPDX-License-Identifier: MulanPSL-2.0
 */

#include <device/timer/clint.h>

#define TICKS_PER_MTIME 128

static Clint clint;
static bool clint_used;

static Clint* clint_alloc(void) {
  if (clint_used) return NULL;
  clint_used = true;
  memset(&clint, 0, sizeof(clint));
  return &clint;
}

bool clint_msip_level(const Clint* dev, unsigned hart) {
  return hart < CLINT_NHART && dev->msip[hart] != 0;
}

bool clint_mtip_level(const Clint* dev, unsigned hart) {
  return hart < CLINT_NHART && dev->mtime >= dev->mtimecmp[hart];
}

static int msip_hart(size_t offset, size_t len) {
  if (len != 4 || (offset & 3) != 0 || offset >= 0x4000) return -1;
  unsigned hart = (unsigned)(offset / 4);
  return hart < CLINT_NHART ? (int)hart : -1;
}

static int mtimecmp_hart(size_t offset, size_t len, unsigned* shift) {
  if (offset < 0x4000 || offset >= 0x4000 + (size_t)CLINT_NHART * 8) return -1;
  size_t rel = offset - 0x4000;
  unsigned hart = (unsigned)(rel / 8);
  unsigned byte = (unsigned)(rel % 8);
  if (len == 8 && byte == 0) {
    *shift = 0;
    return (int)hart;
  }
  if (len == 4 && (byte == 0 || byte == 4)) {
    *shift = byte * 8;
    return (int)hart;
  }
  return -1;
}

static bool mtime_access(size_t offset, size_t len) {
  return (offset == 0xbff8 && (len == 4 || len == 8)) ||
         (offset == 0xbffc && len == 4);
}

static void write_reg(uint64_t* reg, size_t len, unsigned shift,
                      const uint8_t* src) {
  const word_t data = load_le_word(src, len);
  if (len == 8) {
    *reg = data;
    return;
  }
  *reg = (*reg & ~(UINT64_C(0xffffffff) << shift)) |
         ((uint64_t)(uint32_t)data << shift);
}

static bool clint_read(void* ctx, size_t offset, size_t len, uint8_t* dst) {
  const Clint* dev = ctx;
  unsigned shift = 0;
  int hart = msip_hart(offset, len);
  if (hart >= 0) {
    store_le_word(dst, len, dev->msip[hart]);
    return true;
  }
  hart = mtimecmp_hart(offset, len, &shift);
  if (hart >= 0) {
    store_le_word(dst, len, dev->mtimecmp[hart] >> shift);
    return true;
  }
  if (!mtime_access(offset, len)) return false;
  store_le_word(dst, len, dev->mtime >> (offset == 0xbffc ? 32 : 0));
  return true;
}

static bool clint_write(void* ctx, size_t offset, size_t len,
                        const uint8_t* src) {
  Clint* dev = ctx;
  unsigned shift = 0;
  int hart = msip_hart(offset, len);
  if (hart >= 0) {
    dev->msip[hart] = src[0] & 1u;
  } else {
    hart = mtimecmp_hart(offset, len, &shift);
    if (hart >= 0) {
      write_reg(&dev->mtimecmp[hart], len, shift, src);
    } else if (mtime_access(offset, len)) {
      write_reg(&dev->mtime, len, offset == 0xbffc ? 32 : 0, src);
    } else {
      return false;
    }
  }
  return true;
}

static void clint_reset(void* ctx) {
  Clint* dev = ctx;
  Assert(dev != NULL, "CLINT 为空");
  dev->divider = 0;
  dev->mtime = 0;
  for (int hart = 0; hart < CLINT_NHART; hart++) {
    dev->msip[hart] = 0;
    dev->mtimecmp[hart] = UINT64_MAX;
  }
}

static void clint_update(void* ctx) {
  Clint* dev = ctx;
  Assert(dev != NULL, "CLINT 为空");
  if (++dev->divider == TICKS_PER_MTIME) {
    dev->divider = 0;
    dev->mtime++;
  }
}

MemObject clint_init(void) {
  Clint* dev = clint_alloc();
  Assert(dev != NULL, "CLINT 分配失败");
  clint_reset(dev);
  return (MemObject){
      .name = "clint",
      .ctx = dev,
      .read = clint_read,
      .peek = clint_read,
      .write = clint_write,
      .update = clint_update,
  };
}

uint64_t clint_mtime_now(void) { return clint.mtime; }
