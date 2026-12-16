/*
 * SPDX-FileCopyrightText: 2026 ECOS Team <ecos-all@ict.ac.cn>
 *
 * SPDX-License-Identifier: MulanPSL-2.0
 */

#include <common.h>
#include <host/host.h>
#include "../machine/machine.h"
#include <memory/paddr.h>
#include <monitor/monitor.h>
#include <util/log.h>

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

/*
 * 交互调试器（骨架版）。
 * 命令：c(continue) / si [n](step) / info r / x ADDR / q(quit)
 * TODO(M8)：表达式求值、watchpoint、断点、反汇编。
 */

static const char* const abi_name[32] = {
    "zero", "ra", "sp", "gp", "tp",  "t0",  "t1", "t2", "s0", "s1", "a0",
    "a1",   "a2", "a3", "a4", "a5",  "a6",  "a7", "s2", "s3", "s4", "s5",
    "s6",   "s7", "s8", "s9", "s10", "s11", "t3", "t4", "t5", "t6",
};

static void print_regs(void) {
  const CpuState* hart = machine_cpu();
  printf("pc = " FMT_VADDR "  priv = %s\n", vaddr_bits(hart->pc),
         cpu_priv_name(hart->priv));
  for (int i = 0; i < 32; i++) {
    printf("x%-2d/%-4s = " FMT_WORD "%s", i, abi_name[i], (word_t)hart->gpr[i],
           (i % 4 == 3) ? "\n" : "  ");
  }
}

static void cmd_x(const char* arg) {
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

bool ui_mainloop(void) {
  char line[128];

  printf("rviss 交互调试器：c=继续 si=单步 info r=寄存器 x=查内存 q=退出\n");

  for (;;) {
    printf("(rviss) ");
    fflush(stdout);

    if (fgets(line, sizeof(line), stdin) == NULL) return !ferror(stdin);
    line[strcspn(line, "\n")] = '\0';

    if (line[0] == '\0') continue;

    if (strcmp(line, "c") == 0) {
      if (!host_run_steps(UINT64_MAX)) return false;
    } else if (strncmp(line, "si", 2) == 0) {
      uint64_t n = 1;
      if (line[2] != '\0') n = strtoull(line + 3, NULL, 0);
      if (!host_run_steps(n)) return false;
    } else if (strcmp(line, "info r") == 0) {
      print_regs();
    } else if (line[0] == 'x' && line[1] == ' ') {
      cmd_x(line + 2);
    } else if (line[0] == 'q') {
      return true;
    } else {
      printf("未知命令：%s\n", line);
    }
  }
}
