/*
 * SPDX-FileCopyrightText: 2026 ECOS Team <ecos-all@ict.ac.cn>
 *
 * SPDX-License-Identifier: MulanPSL-2.0
 */

#ifndef RVISS_MEMORY_PADDR_H
#define RVISS_MEMORY_PADDR_H

#include <common.h>
#include <device/device.h>

/* Generic physical memory backend. It knows regions and byte transfers only. */
typedef struct {
  paddr_t addr;
  size_t len;
  bool write;
  word_t write_data;
} PaddrRequest;

typedef struct {
  bool fault;
  word_t data;
} PaddrResult;

/* A resolved region-relative span, held only for the current instruction. */
typedef struct {
  const MemObject* object;
  size_t offset;
  size_t len;
} MemTarget;

extern paddr_t mem_base;
extern size_t mem_size;

bool mem_init(paddr_t base, size_t size);
void mem_shutdown(void);

static inline bool mem_in_ram(paddr_t addr, size_t len) {
  const uint64_t bits = paddr_bits(addr);
  const uint64_t base = paddr_bits(mem_base);
  return len > 0 && bits >= base && bits - base < mem_size &&
         len <= mem_size - (size_t)(bits - base);
}

uint8_t* mem_host_ptr(paddr_t addr);
bool mem_install_ram(paddr_t base, size_t size);

/* Physical address lookup and RAM/MMIO callbacks; no RISC-V policy here. */
PaddrResult paddr_access(const PaddrRequest* request);
bool paddr_prepare(paddr_t addr, size_t len, MemTarget* target);
bool mem_target_read(const MemTarget* target, uint8_t* dst);
bool mem_target_peek(const MemTarget* target, uint8_t* dst);
bool mem_target_write(const MemTarget* target, const uint8_t* src);

#endif /* RVISS_MEMORY_PADDR_H */
