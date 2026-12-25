/*
 * SPDX-FileCopyrightText: 2026 ECOS Team <ecos-all@ict.ac.cn>
 *
 * SPDX-License-Identifier: MulanPSL-2.0
 */

#ifndef RVISS_RISCV64_ENCODING_H
#define RVISS_RISCV64_ENCODING_H

#include <common.h>

/*
 * RV64 instruction fields and immediate extraction.
 * See the RISC-V Instruction Set Manual, Volume I, Chapter 2.
 */

static inline bool riscv_is_compressed(uint32_t raw) { return (raw & 3) != 3; }

/* Common fields */
#define RD(i) ((uint8_t)BITS(i, 11, 7))
#define RS1(i) ((uint8_t)BITS(i, 19, 15))
#define RS2(i) ((uint8_t)BITS(i, 24, 20))
#define RS3(i) ((uint8_t)BITS(i, 31, 27))
#define FUNCT3(i) BITS(i, 14, 12)

/* Immediate layouts: I/S/B/U/J */
#define IMM_I(i) ((sword_t)SEXT(BITS(i, 31, 20), 12))
#define IMM_S(i) ((sword_t)SEXT((BITS(i, 31, 25) << 5) | BITS(i, 11, 7), 12))
#define IMM_B(i)                                                               \
  ((sword_t)SEXT((BITS(i, 31, 31) << 12) | (BITS(i, 7, 7) << 11) |             \
                     (BITS(i, 30, 25) << 5) | (BITS(i, 11, 8) << 1),           \
                 13))
#define IMM_U(i) ((sword_t)(int32_t)((uint32_t)(i)&0xfffff000u))
#define IMM_J(i)                                                               \
  ((sword_t)SEXT((BITS(i, 31, 31) << 20) | (BITS(i, 19, 12) << 12) |           \
                     (BITS(i, 20, 20) << 11) | (BITS(i, 30, 21) << 1),         \
                 21))

/* Extend subword results to XLEN. */
static inline word_t ext_s8(word_t v) { return (word_t)(sword_t)(int8_t)v; }
static inline word_t ext_s16(word_t v) { return (word_t)(sword_t)(int16_t)v; }
static inline word_t ext_s32(word_t v) { return (word_t)(sword_t)(int32_t)v; }
static inline word_t ext_u8(word_t v) { return (word_t)(uint8_t)v; }
static inline word_t ext_u16(word_t v) { return (word_t)(uint16_t)v; }
static inline word_t ext_u32(word_t v) { return (word_t)(uint32_t)v; }
static inline word_t ext_none(word_t v) { return v; }

/* LR, AMO and CAS sign-extend the old word on RV64. */
static inline word_t amo_sext(word_t value, int len) {
  return len == 4 ? ext_s32(value) : value;
}

#endif /* RVISS_RISCV64_ENCODING_H */
