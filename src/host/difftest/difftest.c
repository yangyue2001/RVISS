/*
 * SPDX-FileCopyrightText: 2026 ECOS Team <ecos-all@ict.ac.cn>
 *
 * SPDX-License-Identifier: MulanPSL-2.0
 */

#include "difftest.h"
#include <inttypes.h>
#include <machine/machine.h>
#include <stdio.h>

/* The host owns one machine and one reference for the entire run. */
static struct {
  const RefOps *ops;
  void *ref;
  const CpuState *hart;
  RefConfig config;
  uint64_t pc; /* Last matched PC, for diagnostics before the next event. */
  bool unmapped_vector;
  uint64_t exceptions, interrupts, waits;
} diff;

static bool check_state(void) {
  ArchState expected;
  diff.ops->get_state(diff.ref, &expected);
  if (!compare_state(diff.hart, &expected))
    return false;
  diff.pc = expected.pc;
  return true;
}

HostResult difftest_init(const RefOps *ops, const ImageLayout *image) {
  diff.ops = ops;
  diff.hart = machine_hart(0);
  diff.unmapped_vector = false;
  diff.exceptions = diff.interrupts = diff.waits = 0;
  if (!dut_ref_config(image->extent, &diff.config))
    return HOST_ERROR;
  diff.config.mmio = difftest_mmio_init();
  diff.config.store = difftest_store_init(&diff.config);
  diff.ref = ops->create(&diff.config, image);
  if (!diff.ref)
    return HOST_ERROR;
  if (!check_state()) {
    fprintf(stderr, "reset mismatch against %s\n", ops->name);
    return HOST_MISMATCH;
  }
  return HOST_OK;
}

/* A trap can be the last step of a test without a handler. */
bool difftest_can_step(void) {
  if (!diff.unmapped_vector)
    return true;
  fprintf(stderr, "cannot continue at unmapped trap vector 0x%" PRIx64 "\n",
          diff.pc);
  return false;
}

HostResult difftest_check(StepEvent result) {
  static const char *const event[] = {
      [STEP_RETIRED] = "retired",
      [STEP_WAITING] = "WFI wait",
      [STEP_INTERRUPT] = "interrupt",
      [STEP_EXCEPTION] = "exception",
  };
  const uint64_t pc = diff.pc;
  const CpuState *hart = diff.hart;
  if (!diff.ops->step(diff.ref, &hart->inputs)) {
    fprintf(stderr, "%s stopped at step %" PRIu64 " pc=0x%" PRIx64 "\n",
            diff.ops->name, machine_stats().ticks, pc);
    return HOST_ERROR;
  }
  const bool mmio_ok = difftest_mmio_check();
  const bool stores_ok = difftest_store_check();
  if (!check_state() || !mmio_ok || !stores_ok) {
    fprintf(stderr,
            "mismatch against %s at step %" PRIu64 " pc=0x%" PRIx64 " (%s)\n",
            diff.ops->name, machine_stats().ticks, pc, event[result]);
    return HOST_MISMATCH;
  }
  diff.exceptions += result == STEP_EXCEPTION;
  diff.interrupts += result == STEP_INTERRUPT;
  diff.waits += result == STEP_WAITING;
  diff.unmapped_vector =
      (result == STEP_EXCEPTION || result == STEP_INTERRUPT) &&
      (hart->arch.priv == PRV_M || !hart->arch.csr.satp) &&
      diff.pc - diff.config.base >= diff.config.ram_size;
  return HOST_OK;
}

void difftest_report(void) {
  const MachineStats stats = machine_stats();
  printf("RVISS vs %s: matched %" PRIu64 " steps (exceptions: %" PRIu64,
         diff.ops->name, stats.ticks, diff.exceptions);
  if (diff.interrupts || diff.waits)
    printf(", interrupts: %" PRIu64 ", waits: %" PRIu64, diff.interrupts,
           diff.waits);
  puts(")");
}

void difftest_shutdown(void) {
  if (diff.ref) {
    diff.ops->destroy(diff.ref);
    diff.ref = NULL;
  }
}
