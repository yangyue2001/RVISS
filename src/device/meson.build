# SPDX-FileCopyrightText: 2026 ECOS Team <ecos-all@ict.ac.cn>
#
# SPDX-License-Identifier: MulanPSL-2.0

core.add(files('device.c', 'ram/ram.c'))
core.add(when: 'CONFIG_HAS_CLINT', if_true: files('timer/clint.c', '../machine/parts/clint.c'))
core.add(when: 'CONFIG_HAS_UART16550', if_true: files('char/uart16550.c', '../machine/parts/uart16550.c'))
core.add(when: 'CONFIG_HAS_PLIC', if_true: files('intc/plic.c', '../machine/parts/plic.c'))
