/*
 * SPDX-FileCopyrightText: 2026 ECOS Team <ecos-all@ict.ac.cn>
 *
 * SPDX-License-Identifier: MulanPSL-2.0
 */

#include <cpu/cpu.h>
#include <device/char/uart16550.h>
#include <device/intc/plic.h>
#include <inttypes.h>
#include <machine/machine.h>
#include <memory/region.h>
#include <stdio.h>
#include <string.h>

#include "internal.h"

/* Export the wired single-hart board. Addresses and sizes use two 32-bit cells.
 */
static void print_reg(uint64_t base, uint64_t size) {
  printf("reg = <0x%x 0x%x 0x%x 0x%x>;\n", (uint32_t)(base >> 32),
         (uint32_t)base, (uint32_t)(size >> 32), (uint32_t)size);
}

static void print_cpu(uint32_t timebase_hz) {
  const CpuFeatures features = cpu_features();
  printf("  cpus {\n"
         "    #address-cells = <1>;\n"
         "    #size-cells = <0>;\n"
         "    timebase-frequency = <%u>;\n"
         "    cpu@0 {\n"
         "      device_type = \"cpu\";\n"
         "      compatible = \"riscv\";\n"
         "      reg = <0>;\n"
         "      status = \"okay\";\n",
         timebase_hz);
  printf("      riscv,isa-base = \"rv64%s\";\n", features.extensions[0]);
  fputs("      riscv,isa-extensions = ", stdout);
  for (size_t i = 0; i < features.extension_count; i++)
    printf("%s\"%s\"", i ? ", " : "", features.extensions[i]);
  puts(";");
  fputs("      riscv,isa = \"rv64", stdout);
  for (size_t i = 0; i < features.extension_count; i++) {
    const char *ext = features.extensions[i];
    printf("%s%s", ext[1] ? "_" : "", ext);
  }
  puts("\";");
  for (size_t i = 0; i < features.extension_count; i++) {
    const char *ext = features.extensions[i];
    if (strcmp(ext, "zicbom") == 0 || strcmp(ext, "zicboz") == 0 ||
        strcmp(ext, "zicbop") == 0)
      printf("      riscv,%s-block-size = <%u>;\n", ext + 2,
             CPU_CACHE_BLOCK_BYTES);
  }
  printf("      mmu-type = \"riscv,sv%u\";\n", features.max_paging_bits);
  puts("      cpu_intc: interrupt-controller {\n"
       "        compatible = \"riscv,cpu-intc\";\n"
       "        interrupt-controller;\n"
       "        #address-cells = <0>;\n"
       "        #interrupt-cells = <1>;\n"
       "      };\n"
       "    };\n"
       "  };");
}

static bool print_device(const MachineNode *node) {
  const uint64_t base = paddr_bits(node->base);
  const MemRegion *region = mem_region_find(node->base, 1);
  if (strcmp(node->type, "clint") == 0) {
    printf("    timer@%" PRIx64 " {\n", base);
    puts("      compatible = \"riscv,clint0\";\n"
         "      interrupts-extended = <&cpu_intc 3 &cpu_intc 7>;");
  } else if (strcmp(node->type, "plic") == 0) {
    printf("    plic: interrupt-controller@%" PRIx64 " {\n", base);
    puts("      compatible = \"riscv,plic0\";\n"
         "      interrupt-controller;\n"
         "      #address-cells = <0>;\n"
         "      #interrupt-cells = <1>;\n"
         "      interrupts-extended = <&cpu_intc 11 &cpu_intc 9>;");
    printf("      riscv,ndev = <%u>;\n", PLIC_NR_SOURCES - 1u);
  } else if (strcmp(node->type, "uart16550") == 0) {
    const Uart16550 *uart = region->object.ctx;
    printf("    %sserial@%" PRIx64 " {\n",
           uart == machine_console_uart() ? "console_uart: " : "", base);
    puts("      compatible = \"ns16550a\";");
    printf("      clock-frequency = <%u>;\n"
           "      reg-shift = <%u>;\n"
           "      reg-io-width = <%u>;\n",
           uart->input_hz, uart->reg_shift, 1u << uart->reg_shift);
    if (node->irq)
      printf("      interrupt-parent = <&plic>;\n"
             "      interrupts = <%u>;\n",
             node->irq);
  } else {
    fprintf(stderr, "cannot export device tree node %s\n", node->type);
    return false;
  }
  fputs("      ", stdout);
  print_reg(base, region->size);
  puts("    };");
  return true;
}

bool host_dump_dts(void) {
  const MachineConfig *cfg = machine_config();
  puts("/dts-v1/;\n\n"
       "/ {\n"
       "  model = \"RVISS\";\n"
       "  compatible = \"rviss,virt\";\n"
       "  #address-cells = <2>;\n"
       "  #size-cells = <2>;");
  if (machine_console_uart())
    puts("  aliases { serial0 = &console_uart; };\n"
         "  chosen { stdout-path = \"serial0:115200n8\"; };");
  print_cpu(cfg->timebase_hz);
  const uint64_t base = paddr_bits(cfg->ram_base);
  printf("  memory@%" PRIx64 " {\n    device_type = \"memory\";\n    ", base);
  print_reg(base, cfg->ram_size);
  puts("  };\n"
       "  soc {\n"
       "    compatible = \"simple-bus\";\n"
       "    #address-cells = <2>;\n"
       "    #size-cells = <2>;\n"
       "    ranges;");
  for (int i = 0; i < cfg->nr_node; i++)
    if (!print_device(&cfg->node[i]))
      return false;
  puts("  };\n};");
  return fflush(stdout) == 0 && !ferror(stdout);
}
