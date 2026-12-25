/*
 * SPDX-FileCopyrightText: 2026 ECOS Team <ecos-all@ict.ac.cn>
 *
 * SPDX-License-Identifier: MulanPSL-2.0
 */

#include "decode.h"
#include <common/log.h>

#include "encoding.h"
#include "instr/exec.h"

/* formats.def calls decode_##d from the generated unpack helpers. */
#include "instr/c/operands.h"  // IWYU pragma: keep
#include "instr/fp/operands.h" // IWYU pragma: keep
#include "instr/operands.h"    // IWYU pragma: keep

#define INSTR DECLARE_EXEC
#include "instr/all.def"
#undef INSTR

/* A false result marks a reserved encoding. Do not try other entries. */
typedef bool (*DHelper)(uint32_t instr, ExecOperands *operands);

/* INSTR(name, pattern, decode, exec) pairs two reusable functions. */
typedef struct {
  const char *name;
  const char *pattern;
  uint32_t key, mask;
  DHelper decode; /* NONE maps to NULL: no operands to extract. */
  EHelper exec;
} InstrEntry;

/* Use the union only for dispatch. Typed handlers catch mismatches at compile
 * time. */
#define FORMAT(d, type, field)                                                 \
  _Static_assert(_Generic(((ExecOperands *)0)->field, type : 1, default : 0),  \
                 #d " has the wrong ExecOperands member");                     \
  static bool decode_##d(uint32_t, type *);                                    \
  static inline bool unpack_##d(uint32_t i, ExecOperands *op) {                \
    return decode_##d(i, &op->field);                                          \
  }                                                                            \
  static inline TrapResult call_##d(Exec_##d *fn, ExecContext *ctx,            \
                                    const ExecOperands *op) {                  \
    return fn(ctx, &op->field);                                                \
  }
#include "instr/formats.def"
#undef FORMAT

static inline TrapResult call_NONE(Exec_NONE *fn, ExecContext *ctx,
                                   const ExecOperands *op) {
  (void)op;
  return fn(ctx);
}

#define INSTR(n, p, d, e)                                                      \
  static TrapResult run_##n(ExecContext *ctx, const ExecOperands *op) {        \
    return call_##d(exec_##e, ctx, op);                                        \
  }
#include "instr/all.def"
#undef INSTR

#define unpack_NONE NULL
#define INSTR(n, p, d, e)                                                      \
  {.name = #n, .pattern = p, .decode = unpack_##d, .exec = run_##n},
static InstrEntry instr_table[] = {
#include "instr/all.def"
};
#undef INSTR
#undef unpack_NONE

enum { NR_INSTRS = ARRLEN(instr_table), NR_FUNCT3 = 8 };

typedef struct {
  unsigned start, count;
} DecodeBucket;

/* 32-bit opcodes end in 11. Reserve a row for each of the three C quadrants. */
enum { NR_OPCODES = 32, NR_QUADRANTS = 3 };
static DecodeBucket buckets[NR_OPCODES + NR_QUADRANTS][NR_FUNCT3];
static const InstrEntry *candidates[NR_INSTRS * NR_FUNCT3];
static bool decode_index_ready;

static unsigned opcode_row(uint32_t instr) {
  return riscv_is_compressed(instr) ? NR_OPCODES + (instr & 3)
                                    : BITS(instr, 6, 2);
}

static unsigned funct3_shift(unsigned row) {
  return row < NR_OPCODES ? 12 : 13;
}

static void compile_pattern(InstrEntry *e) {
  unsigned width = 0;
  uint32_t key = 0, mask = 0;
  for (const char *p = e->pattern; *p; p++) {
    if (*p == ' ')
      continue;
    if (*p != '0' && *p != '1' && *p != '?')
      panic("invalid encoding for %s: %s", e->name, e->pattern);
    key = (key << 1) | (*p == '1');
    mask = (mask << 1) | (*p != '?');
    width++;
  }
  const bool compressed = riscv_is_compressed(key);
  const unsigned fixed = compressed ? 3 : 0x7f;
  if (width != (compressed ? 16 : 32) || (mask & fixed) != fixed)
    panic("invalid instruction length or opcode for %s: %s", e->name,
          e->pattern);
  e->key = key;
  e->mask = mask;
}

/* Put special cases first. A broader earlier pattern can hide a later entry. */
static void check_shadowing(unsigned index) {
  const InstrEntry *e = &instr_table[index];
  for (unsigned i = 0; i < index; i++) {
    const InstrEntry *prev = &instr_table[i];
    if ((e->mask & prev->mask) == prev->mask &&
        (e->key & prev->mask) == prev->key)
      panic("instruction %s is fully shadowed by earlier entry %s", e->name,
            prev->name);
  }
}

void riscv_decode_init(void) {
  /* Hart resets are serialized. The index depends only on the build. */
  if (decode_index_ready)
    return;

  for (unsigned i = 0; i < NR_INSTRS; i++) {
    compile_pattern(&instr_table[i]);
    check_shadowing(i);
  }

  /* Collect candidates in list order. Wildcard funct3 bits may select several
   * buckets. */
  unsigned total = 0;
  for (unsigned row = 0; row < ARRLEN(buckets); row++) {
    const unsigned shift = funct3_shift(row);
    for (unsigned f = 0; f < NR_FUNCT3; f++) {
      DecodeBucket *bucket = &buckets[row][f];
      bucket->start = total;
      for (unsigned i = 0; i < NR_INSTRS; i++) {
        const InstrEntry *e = &instr_table[i];
        if (opcode_row(e->key) != row)
          continue;
        const unsigned mask = (e->mask >> shift) & 7;
        if ((f & mask) != ((e->key >> shift) & 7))
          continue;
        candidates[total++] = e;
      }
      bucket->count = total - bucket->start;
    }
  }
  decode_index_ready = true;
  Log("decoder: %u instructions, %u candidate entries", NR_INSTRS, total);
}

bool riscv_decode(uint32_t instr, Decode *s) {
  Assert(decode_index_ready, "riscv_decode_init() was not called");
  Assert(s != NULL, "riscv_decode: missing result buffer");
  const unsigned row = opcode_row(instr);
  const unsigned funct3 = (instr >> funct3_shift(row)) & 7;
  const DecodeBucket *bucket = &buckets[row][funct3];
  for (unsigned i = 0; i < bucket->count; i++) {
    const InstrEntry *e = candidates[bucket->start + i];
    if ((instr & e->mask) != e->key)
      continue;
    if (e->decode && !e->decode(instr, &s->operands))
      return false;
    s->exec = e->exec;
    return true;
  }
  return false;
}
