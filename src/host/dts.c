/*
 * SPDX-FileCopyrightText: 2026 ECOS Team <ecos-all@ict.ac.cn>
 *
 * SPDX-License-Identifier: MulanPSL-2.0
 */

#include <cpu/cpu.h>
#include <device/char/uart16550.h>
#include <device/intc/plic.h>
#include <host/host.h>
#include <inttypes.h>

#include "../machine/machine.h"

/* 输出已接线的单 hart 板卡。地址和长度均按两个 32 位 cell 编码。 */
static void print_reg(uint64_t base, uint64_t size) {
  printf("reg = <0x%x 0x%x 0x%x 0x%x>;\n", (uint32_t)(base >> 32),
         (uint32_t)base, (uint32_t)(size >> 32), (uint32_t)size);
}

static void print_cpu(uint32_t timebase_hz) {
  const CpuFeatures features = cpu_features();
  printf(
      "  cpus {\n"
      "    #address-cells = <1>;\n"
      "    #size-cells = <0>;\n"
      "    timebase-frequency = <%u>;\n"
      "    cpu@0 {\n"
      "      device_type = \"cpu\";\n"
      "      compatible = \"riscv\";\n"
      "      reg = <0>;\n"
      "      status = \"okay\";\n",
      timebase_hz);
  /* 声明固定 RV64GC 基线，不让可选加速扩展改变 Linux 启动配置。 */
  puts("      riscv,isa-base = \"rv64i\";");
  fputs(
      "      riscv,isa-extensions = \"i\", \"m\", \"a\", \"f\", \"d\", \"c\", "
      "\"zicsr\", \"zifencei\"",
      stdout);
  puts(features.zicntr ? ", \"zicntr\";" : ";");
  printf("      riscv,isa = \"rv64imafdc%s_zicsr_zifencei\";\n",
         features.zicntr ? "_zicntr" : "");
  if (features.max_paging_bits)
    printf("      mmu-type = \"riscv,sv%u\";\n", features.max_paging_bits);
  puts(
      "      cpu_intc: interrupt-controller {\n"
      "        compatible = \"riscv,cpu-intc\";\n"
      "        interrupt-controller;\n"
      "        #address-cells = <0>;\n"
      "        #interrupt-cells = <1>;\n"
      "      };\n"
      "    };\n"
      "  };");
}

static bool print_device(const MachineNode* node) {
  const uint64_t base = paddr_bits(node->base);
  const MemRegion* region = mem_region_find(node->base, 1);
  if (strcmp(node->type, "clint") == 0) {
    printf("    timer@%" PRIx64 " {\n", base);
    puts(
        "      compatible = \"riscv,clint0\";\n"
        "      interrupts-extended = <&cpu_intc 3 &cpu_intc 7>;");
  } else if (strcmp(node->type, "plic") == 0) {
    printf("    plic: interrupt-controller@%" PRIx64 " {\n", base);
    puts(
        "      compatible = \"riscv,plic0\";\n"
        "      interrupt-controller;\n"
        "      #address-cells = <0>;\n"
        "      #interrupt-cells = <1>;\n"
        "      interrupts-extended = <&cpu_intc 11 &cpu_intc 9>;");
    printf("      riscv,ndev = <%u>;\n", PLIC_NR_SOURCES - 1u);
  } else if (strcmp(node->type, "uart16550") == 0) {
    const Uart16550* uart = region->object.ctx;
    printf("    %sserial@%" PRIx64 " {\n",
           uart == machine_console_uart() ? "console_uart: " : "", base);
    puts("      compatible = \"ns16550a\";");
    printf(
        "      clock-frequency = <%u>;\n"
        "      reg-shift = <%u>;\n"
        "      reg-io-width = <%u>;\n",
        uart->input_hz, uart->reg_shift, 1u << uart->reg_shift);
    if (node->irq)
      printf(
          "      interrupt-parent = <&plic>;\n"
          "      interrupts = <%u>;\n",
          node->irq);
  } else {
    fprintf(stderr, "无法导出设备树节点 %s\n", node->type);
    return false;
  }
  fputs("      ", stdout);
  print_reg(base, region->size);
  puts("    };");
  return true;
}

bool host_dump_dts(void) {
  const MachineConfig* cfg = machine_config();
  puts(
      "/dts-v1/;\n\n"
      "/ {\n"
      "  model = \"RVISS\";\n"
      "  compatible = \"rviss,virt\";\n"
      "  #address-cells = <2>;\n"
      "  #size-cells = <2>;");
  if (machine_console_uart())
    puts(
        "  aliases { serial0 = &console_uart; };\n"
        "  chosen { stdout-path = \"serial0:115200n8\"; };");
  print_cpu(cfg->timebase_hz);
  const uint64_t base = paddr_bits(cfg->ram_base);
  printf("  memory@%" PRIx64 " {\n    device_type = \"memory\";\n    ", base);
  print_reg(base, cfg->ram_size);
  puts(
      "  };\n"
      "  soc {\n"
      "    compatible = \"simple-bus\";\n"
      "    #address-cells = <2>;\n"
      "    #size-cells = <2>;\n"
      "    ranges;");
  for (int i = 0; i < cfg->nr_node; i++)
    if (!print_device(&cfg->node[i])) return false;
  puts("  };\n};");
  return fflush(stdout) == 0 && !ferror(stdout);
}
