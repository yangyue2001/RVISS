# SPDX-FileCopyrightText: 2026 ECOS Team <ecos-all@ict.ac.cn>
#
# SPDX-License-Identifier: MulanPSL-2.0

host_sources += files('difftest.c', 'compare.c', 'dut.c', 'mmio.c', 'store.c')
if 'spike' in get_option('difftest')
  subdir('ref/spike')
endif
