/*
 * SPDX-FileCopyrightText: 2026 ECOS Team <ecos-all@ict.ac.cn>
 *
 * SPDX-License-Identifier: MulanPSL-2.0
 */

#include <common.h>
#include <device/device.h>
#include <memory/paddr.h>

bool paddr_prepare(paddr_t addr, size_t len, MemTarget* target) {
  if (target == NULL) return false;
  const MemRegion* region = mem_region_find(addr, len);
  if (region == NULL) return false;
  const uint64_t delta = paddr_bits(addr) - paddr_bits(region->base);
  if (delta > SIZE_MAX) return false;
  *target = (MemTarget){
      .object = &region->object, .offset = (size_t)delta, .len = len};
  return true;
}

bool mem_target_read(const MemTarget* target, uint8_t* dst) {
  const MemObject* obj = target->object;
  return obj->read && obj->read(obj->ctx, target->offset, target->len, dst);
}

bool mem_target_peek(const MemTarget* target, uint8_t* dst) {
  const MemObject* obj = target->object;
  return obj->peek && obj->peek(obj->ctx, target->offset, target->len, dst);
}

bool mem_target_write(const MemTarget* target, const uint8_t* src) {
  const MemObject* obj = target->object;
  return obj->write && obj->write(obj->ctx, target->offset, target->len, src);
}

PaddrResult paddr_access(const PaddrRequest* request) {
  Assert(request != NULL, "paddr_access 缺少请求");
  Assert(request->len >= 1 && request->len <= sizeof(word_t),
         "paddr_access 长度非法");

  MemTarget target;
  if (!paddr_prepare(request->addr, request->len, &target))
    return (PaddrResult){.fault = true};

  uint8_t bytes[sizeof(word_t)];
  if (request->write) {
    store_le_word(bytes, request->len, request->write_data);
    if (!mem_target_write(&target, bytes)) return (PaddrResult){.fault = true};
    return (PaddrResult){0};
  }
  if (!mem_target_read(&target, bytes)) return (PaddrResult){.fault = true};
  return (PaddrResult){.data = load_le_word(bytes, request->len)};
}
