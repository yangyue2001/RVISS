# SPDX-FileCopyrightText: 2026 ECOS Team <ecos-all@ict.ac.cn>
#
# SPDX-License-Identifier: MulanPSL-2.0

riscv.add(files(
  'cpu.c',
  'features.c',
  'fetch.c',
  'decode.c',
  'step.c',
  'mmu/access.c',
  'mmu/mmu.c',
  'trap/intr.c',
  'trap/trap.c',
))
riscv.add(when: 'CONFIG_RV_PMP', if_true: files('mmu/pmp.c'))
subdir('csr')
subdir('instr')
