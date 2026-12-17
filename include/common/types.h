/*
 * SPDX-FileCopyrightText: 2026 ECOS Team <ecos-all@ict.ac.cn>
 *
 * SPDX-License-Identifier: MulanPSL-2.0
 */

#ifndef RVISS_COMMON_TYPES_H
#define RVISS_COMMON_TYPES_H

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

/*
 * RVISS targets RV64, so register and address types are 64 bits wide.
 */

typedef uint64_t word_t; /* Unsigned register-sized word */
typedef int64_t sword_t; /* Signed register-sized word */
typedef word_t reg_t;    /* Register type shared by the engine and target */
typedef word_t freg_t;
/* Keep guest virtual and physical addresses distinct in the C type system. */
typedef struct {
  uint64_t bits;
} vaddr_t;
typedef struct {
  uint64_t bits;
} paddr_t;

static inline vaddr_t vaddr_from_bits(uint64_t bits) {
  return (vaddr_t){.bits = bits};
}
static inline uint64_t vaddr_bits(vaddr_t addr) { return addr.bits; }
static inline vaddr_t vaddr_add(vaddr_t addr, uint64_t offset) {
  return vaddr_from_bits(addr.bits + offset);
}
static inline uint64_t vaddr_distance(vaddr_t high, vaddr_t low) {
  return high.bits - low.bits;
}
static inline bool vaddr_equal(vaddr_t lhs, vaddr_t rhs) {
  return lhs.bits == rhs.bits;
}
static inline bool vaddr_aligned(vaddr_t addr, uint64_t alignment) {
  return (addr.bits & (alignment - 1)) == 0;
}

static inline paddr_t paddr_from_bits(uint64_t bits) {
  return (paddr_t){.bits = bits};
}
static inline uint64_t paddr_bits(paddr_t addr) { return addr.bits; }
static inline paddr_t paddr_add(paddr_t addr, uint64_t offset) {
  return paddr_from_bits(addr.bits + offset);
}
static inline uint64_t paddr_distance(paddr_t high, paddr_t low) {
  return high.bits - low.bits;
}
static inline bool paddr_equal(paddr_t lhs, paddr_t rhs) {
  return lhs.bits == rhs.bits;
}

#define FMT_WORD "0x%016lx"
#define FMT_PADDR "0x%016lx"
#define FMT_VADDR "0x%016lx"

#define ARRLEN(a) (sizeof(a) / sizeof((a)[0]))

#endif /* RVISS_COMMON_TYPES_H */
