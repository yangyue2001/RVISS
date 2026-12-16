# SPDX-FileCopyrightText: 2026 ECOS Team <ecos-all@ict.ac.cn>
#
# SPDX-License-Identifier: MulanPSL-2.0

core.add(files(
  'host/run.c',
  'host/host_mem.c',
  'host/host_time.c',
  'machine/board.c',
  'machine/irq.c',
  'machine/machine.c',
  'memory/image.c',
  'memory/paddr.c',
  'monitor/monitor.c',
  'monitor/ui.c',
  'util/config.c',
  'util/log.c',
  'util/panic.c',
))
core.add(when: 'CONFIG_HAS_UART16550', if_true: files('host/console.c'))
subdir('device')
subdir('target/riscv64')
