/*
 * SPDX-FileCopyrightText: 2026 ECOS Team <ecos-all@ict.ac.cn>
 *
 * SPDX-License-Identifier: MulanPSL-2.0
 */

#include "../../machine/machine.h"
#include <common.h>
#include <host/host.h>
#include <host/monitor.h>

#include <signal.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

/*
 * Interactive debugger.
 * Commands: c (continue), si [n] (step), info r, x ADDR, q (quit).
 * TODO(M8): expressions, watchpoints, breakpoints and disassembly.
 */

static const char *const abi_name[32] = {
    "zero", "ra", "sp", "gp", "tp",  "t0",  "t1", "t2", "s0", "s1", "a0",
    "a1",   "a2", "a3", "a4", "a5",  "a6",  "a7", "s2", "s3", "s4", "s5",
    "s6",   "s7", "s8", "s9", "s10", "s11", "t3", "t4", "t5", "t6",
};

static void print_regs(void) {
  const CpuState *hart = machine_hart(0);
  printf("pc = " FMT_VADDR "  priv = %s\n", vaddr_bits(hart->pc),
         cpu_priv_name(hart->priv));
  for (int i = 0; i < 32; i++) {
    printf("x%-2d/%-4s = " FMT_WORD "%s", i, abi_name[i], (word_t)hart->gpr[i],
           (i % 4 == 3) ? "\n" : "  ");
  }
}

static void cmd_x(const char *arg) {
  const paddr_t addr = paddr_from_bits(strtoull(arg, NULL, 0));
  for (int row = 0; row < 4; row++) {
    const paddr_t row_addr = paddr_add(addr, (size_t)row * 16);
    printf(FMT_PADDR ":", paddr_bits(row_addr));
    for (int i = 0; i < 4; i++) {
      word_t value;
      if (host_mem_peek(paddr_add(row_addr, (size_t)i * 4), 4, &value))
        printf(" %08lx", (unsigned long)value);
      else
        printf(" ????????");
    }
    printf("\n");
  }
}

static void pause_execution(int signo) {
  (void)signo;
  host_set_pause_request(true);
}

/* Handle Ctrl+C only while running the guest. The handler just requests a
 * pause. */
static RunReason debug_run(uint64_t budget) {
  struct sigaction action = {.sa_handler = pause_execution}, previous;
  sigemptyset(&action.sa_mask);
  if (sigaction(SIGINT, &action, &previous) != 0) {
    perror("sigaction");
    return RUN_ERROR;
  }
  const RunReason reason = monitor_execute(budget);
  if (sigaction(SIGINT, &previous, NULL) != 0) {
    perror("sigaction");
    return RUN_ERROR;
  }
  /* Ctrl+C during the stats report must not pause the next run. */
  host_set_pause_request(false);
  return reason;
}

bool ui_mainloop(void) {
  char line[128];

  printf("rviss debugger: c=continue Ctrl+C=pause si=step info r=registers "
         "x=examine memory q=quit\n");

  for (;;) {
    printf("(rviss) ");
    fflush(stdout);

    if (fgets(line, sizeof(line), stdin) == NULL)
      return !ferror(stdin);
    line[strcspn(line, "\n")] = '\0';

    if (line[0] == '\0')
      continue;

    const bool step = strcmp(line, "si") == 0 || strncmp(line, "si ", 3) == 0;
    if (strcmp(line, "c") == 0 || step) {
      uint64_t n = step ? 1 : UINT64_MAX;
      if (step && line[2])
        n = strtoull(line + 3, NULL, 0);
      const RunReason reason = debug_run(n);
      if (reason == RUN_ERROR)
        return false;
      if (reason == RUN_HALTED)
        return true;
    } else if (strcmp(line, "info r") == 0) {
      print_regs();
    } else if (line[0] == 'x' && line[1] == ' ') {
      cmd_x(line + 2);
    } else if (line[0] == 'q') {
      return true;
    } else {
      printf("Unknown command: %s\n", line);
    }
  }
}
