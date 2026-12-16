# SPDX-FileCopyrightText: 2026 ECOS Team <ecos-all@ict.ac.cn>
#
# SPDX-License-Identifier: MulanPSL-2.0

core.add(files(
  'host/run.c',
  'host/debug/memory.c',
  'host/os.c',
  'host/board.c',
  'machine/irq.c',
  'machine/machine.c',
  'host/image.c',
  'memory/paddr.c',
  'memory/ram.c',
  'memory/region.c',
  'host/monitor.c',
  'host/debug/ui.c',
  'host/cli.c',
  'common/log.c',
  'common/mapping.c',
  'common/panic.c',
))
core.add(when: 'CONFIG_HAS_UART16550', if_true: files('host/console.c'))
subdir('device')
subdir('target/riscv64')
