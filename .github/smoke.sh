#!/bin/sh
# SPDX-FileCopyrightText: 2026 ECOS Team <ecos-all@ict.ac.cn>
#
# SPDX-License-Identifier: MulanPSL-2.0

set -eu

build=$1
set -- -march=rv64gc
if grep -Fxq CONFIG_RV_ZBA=y "$build/.config"; then
    set -- -march=rv64gc_zba --defsym ZBA=1
fi
riscv64-linux-gnu-as "$@" -o "$build/smoke.o" "$(dirname "$0")/smoke.S"
# Keep ELF headers out of the load segment below the board's RAM base.
riscv64-linux-gnu-ld -n -Ttext=0x80000000 -e _start -o "$build/smoke.elf" "$build/smoke.o"

# Reaching the step limit alone also exits successfully on a guest trap.
if ! "$build/rviss" --steps 64 --log "$build/smoke.log" "$build/smoke.elf" > "$build/smoke.uart" ||
   ! printf OK | cmp - "$build/smoke.uart"; then
    cat "$build/smoke.log" >&2
    exit 1
fi
echo "RVISS UART: OK"
