# SPDX-FileCopyrightText: 2026 ECOS Team <ecos-all@ict.ac.cn>
#
# SPDX-License-Identifier: MulanPSL-2.0

riscv.add(files(
  'a/zaamo/exec.c',
  'a/zalrsc/exec.c',
  'd/exec.c',
  'f/exec.c',
  'i/exec.c',
  'm/exec.c',
  'm/zmmul/exec.c',
  'priv-m/exec.c',
  'priv-s/exec.c',
  'zicsr/exec.c',
  'zifencei/exec.c',
))

riscv.add(when: 'CONFIG_RV_SVINVAL', if_true: files('svinval/exec.c'))
riscv.add(when: 'CONFIG_RV_ZACAS', if_true: files('zacas/exec.c'))
riscv.add(when: 'CONFIG_RV_ZBA', if_true: files('b/zba/exec.c'))
riscv.add(when: 'CONFIG_RV_ZBS', if_true: files('b/zbs/exec.c'))
riscv.add(when: 'CONFIG_RV_ZBC', if_true: files('zbc/exec.c'))
# SourceSet includes the common Zbb/Zbkb operations once when both are enabled.
riscv.add(when: 'CONFIG_RV_ZBB', if_true: files('b/zbb/exec.c', 'b/zbb/shared.c'))
riscv.add(when: 'CONFIG_RV_ZBKB', if_true: files('zbkb/exec.c', 'b/zbb/shared.c'))
riscv.add(when: 'CONFIG_RV_ZFA', if_true: files('zfa/exec.c'))
riscv.add(when: 'CONFIG_RV_ZICOND', if_true: files('zicond/exec.c'))
riscv.add(when: 'CONFIG_RV_ZIMOP', if_true: files('zimop/exec.c'))
riscv.add(when: 'CONFIG_RV_ZAWRS', if_true: files('zawrs/exec.c'))
riscv.add(when: 'CONFIG_RV_HAS_CBO', if_true: files('cbo/exec.c'))
