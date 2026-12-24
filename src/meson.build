# SPDX-FileCopyrightText: 2026 ECOS Team <ecos-all@ict.ac.cn>
#
# SPDX-License-Identifier: MulanPSL-2.0

common_sources = files('common/log.c', 'common/mapping.c', 'common/panic.c')
memory_sources = files('memory/paddr.c', 'memory/ram.c', 'memory/region.c')

riscv = ss.source_set()
subdir('target/riscv64')
riscv_sources = riscv.apply(config, strict: false).sources()

if not get_option('build_cli')
  subdir_done()
endif

host = ss.source_set()
host.add(files(
  'host/board.c',
  'host/cli.c',
  'host/dts.c',
  'host/debug/memory.c',
  'host/debug/ui.c',
  'host/host.c',
  'host/image.c',
  'host/monitor.c',
  'host/os.c',
  'host/run.c',
))
host.add(when: 'CONFIG_HAS_UART16550', if_true: files('host/console.c'))

machine = ss.source_set()
machine.add(files('machine/irq.c', 'machine/machine.c'))
subdir('device')

host_sources = host.apply(config, strict: false).sources()
machine_sources = machine.apply(config, strict: false).sources()
