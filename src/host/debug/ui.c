/*
 * SPDX-FileCopyrightText: 2026 ECOS Team <ecos-all@ict.ac.cn>
 *
 * SPDX-License-Identifier: MulanPSL-2.0
 */

#include <common.h>
#include <host/monitor.h>
#include <host/run.h>
#include <machine/machine.h>
#include <signal.h>
#include <stdio.h>
#include <string.h>

#include "../internal.h"
#include "../parse.h"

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
  const CpuArchState *arch = &machine_hart(0)->arch;
  printf("pc = " FMT_VADDR "  priv = %s\n", vaddr_bits(arch->pc),
         cpu_priv_name(arch->priv));
  for (int i = 0; i < 32; i++) {
    printf("x%-2d/%-4s = " FMT_WORD "%s", i, abi_name[i], (word_t)arch->gpr[i],
           (i % 4 == 3) ? "\n" : "  ");
  }
}

static bool parse_arg(const char *arg, uint64_t *value) {
  return host_parse_uint(arg + strspn(arg, " \t"), 0, value);
}

static void cmd_x(const char *arg) {
  enum { ROWS = 4, ROW_BYTES = 16, WORD_BYTES = 4 };
  uint64_t base;
  if (!parse_arg(arg, &base) || base > UINT64_MAX - (ROWS * ROW_BYTES - 1)) {
    fprintf(stderr, "x requires a valid address for a %u-byte range\n",
            ROWS * ROW_BYTES);
    return;
  }
  const paddr_t addr = paddr_from_bits(base);
  for (size_t row = 0; row < ROWS; row++) {
    const paddr_t row_addr = paddr_add(addr, row * ROW_BYTES);
    printf(FMT_PADDR ":", paddr_bits(row_addr));
    for (size_t offset = 0; offset < ROW_BYTES; offset += WORD_BYTES) {
      word_t value;
      if (host_mem_peek(paddr_add(row_addr, offset), WORD_BYTES, &value))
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

RunReason ui_mainloop(void) {
  char line[128];
  RunReason reason = RUN_PAUSED;

  printf("rviss debugger: c=continue Ctrl+C=pause si=step info r=registers "
         "x=examine memory q=quit\n");

  for (;;) {
    printf("(rviss) ");
    fflush(stdout);

    if (fgets(line, sizeof(line), stdin) == NULL)
      return ferror(stdin) ? RUN_ERROR : reason;
    if (!strchr(line, '\n') && !feof(stdin)) {
      int c;
      do {
        c = getchar();
      } while (c != '\n' && c != EOF);
      fprintf(stderr, "command too long\n");
      continue;
    }
    size_t len = strlen(line);
    while (len && strchr(" \t\r\n", line[len - 1]))
      line[--len] = '\0';

    if (line[0] == '\0')
      continue;

    const bool step = strcmp(line, "si") == 0 || strncmp(line, "si ", 3) == 0;
    if (strcmp(line, "c") == 0 || step) {
      if (reason == RUN_MISMATCH) {
        fprintf(stderr,
                "DiffTest stopped at the first mismatch; use info r, x or q\n");
        continue;
      }
      uint64_t n = step ? 1 : UINT64_MAX;
      if (step && line[2] && !parse_arg(line + 3, &n)) {
        fprintf(stderr, "si requires a non-negative step count\n");
        continue;
      }
      reason = debug_run(n);
      if (reason == RUN_ERROR || reason == RUN_HALTED)
        return reason;
    } else if (strcmp(line, "info r") == 0) {
      print_regs();
    } else if (line[0] == 'x' && line[1] == ' ') {
      cmd_x(line + 2);
    } else if (line[0] == 'q') {
      return reason;
    } else {
      printf("Unknown command: %s\n", line);
    }
  }
}
