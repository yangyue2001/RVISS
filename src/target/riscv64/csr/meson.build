# SPDX-FileCopyrightText: 2026 ECOS Team <ecos-all@ict.ac.cn>
#
# SPDX-License-Identifier: MulanPSL-2.0

riscv.add(files(
  'csr.c',
  'table.c',
  'priv.c',
  'f/f.c',
  'priv-m/priv-m.c',
  'priv-s/priv-s.c',
))

riscv.add(when: 'CONFIG_RV_PMP', if_true: files('pmp/pmp.c'))
riscv.add(when: 'CONFIG_RV_SSCOFPMF', if_true: files('sscofpmf/sscofpmf.c'))
riscv.add(when: 'CONFIG_RV_SSTC', if_true: files('sstc/sstc.c'))
riscv.add(when: 'CONFIG_RV_ZICNTR', if_true: files('zicntr/zicntr.c'))
riscv.add(when: 'CONFIG_RV_ZIHPM', if_true: files('zihpm/zihpm.c'))
