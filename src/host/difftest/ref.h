/*
 * SPDX-FileCopyrightText: 2026 ECOS Team <ecos-all@ict.ac.cn>
 *
 * SPDX-License-Identifier: MulanPSL-2.0
 */

#ifndef RVISS_DIFFTEST_REF_H
#define RVISS_DIFFTEST_REF_H

#include <cpu/inputs.h>
#include <host/image.h>
#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

/* Replay only the current event's device access, never touch a live device. */
typedef struct {
  bool (*load)(uint64_t addr, size_t len, uint8_t *dst);
  bool (*store)(uint64_t addr, size_t len, const uint8_t *src);
} RefMmio;

/* Report a physical RAM write. The written bytes must be readable after
 * step() returns and stay valid until the next step. */
typedef void (*RefStore)(uint64_t addr, size_t len, const uint8_t *bytes);

/* The DUT owns ram. Copy only the supplied ranges during create(), then
 * access reference RAM independently of subsequent DUT writes. */
typedef struct {
  uint64_t base, reset_pc;
  size_t ram_size;
  const uint8_t *ram;
  const char *const *extensions;
  size_t extension_count;
  unsigned paging_bits, pmp_entries;
  uint64_t pmp_granularity_bytes;
  bool misaligned;
  RefMmio mmio;
  RefStore store;
} RefConfig;

typedef struct {
  uint64_t pc, gpr[32], fpr[32];
  uint64_t fcsr, minstret;
  uint64_t mip, mie, mideleg, mstatus;
  uint64_t mepc, mcause, mtval;
  uint64_t sepc, scause, stval;
  unsigned priv;
  bool waiting;
} ArchState;

/* Step one event with the same sampled inputs as the DUT. Traps and WFI
 * waits are valid events. False means a reference failure. */
typedef struct RefOps {
  const char *name;
  void *(*create)(const RefConfig *cfg, const ImageLayout *image);
  void (*destroy)(void *ref);
  bool (*step)(void *ref, const HartInputs *inputs);
  void (*get_state)(void *ref, ArchState *state);
} RefOps;

#ifdef __cplusplus
extern "C" {
#endif
extern const RefOps spike_ops;
#ifdef __cplusplus
}
#endif

#endif
