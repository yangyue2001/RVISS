# SPDX-FileCopyrightText: 2026 ECOS Team <ecos-all@ict.ac.cn>
#
# SPDX-License-Identifier: MulanPSL-2.0

riscv.add(files(
  'cpu.c',
  'decode.c',
  'step.c',
  'csr/csr.c',
  'csr/priv-m/priv-m.c',
  'csr/priv-s/priv-s.c',
  'csr/priv-u/priv-u.c',
  'mmu/access.c',
  'mmu/mmu.c',
  'mmu/pmp.c',
  'trap/intr.c',
  'trap/trap.c',
))
riscv.add(when: 'CONFIG_RV_ZICNTR', if_true: files('csr/zicntr/zicntr.c'))
riscv.add(when: 'CONFIG_RV_PMP', if_true: files('csr/priv-m/pmp.c'))
subdir('instr')
