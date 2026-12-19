#!/bin/sh
# SPDX-FileCopyrightText: 2026 ECOS Team <ecos-all@ict.ac.cn>
#
# SPDX-License-Identifier: MulanPSL-2.0

set -eu

build=$1
enabled() {
    grep -Fxq "CONFIG_RV_$1=y" "$build/.config"
}

set -- -march=rv64gc
if enabled ZBA; then
    set -- -march=rv64gc_zba --defsym ZBA=1
fi
if enabled ZBA && enabled ZBB && enabled ZBS; then
    set -- "$@" --defsym FULL_B=1
fi
if enabled ZICNTR; then
    set -- "$@" --defsym ZICNTR=1
fi
for ext in ZICBOZ ZICBOM SVPBMT SSTC ZIHPM SSCOFPMF ZICOND ZIMOP ZCMOP ZAWRS; do
    if enabled "$ext"; then
        set -- "$@" --defsym "$ext=1"
    fi
done
if grep -Fxq CONFIG_RVB23=y "$build/.config"; then
    set -- "$@" --defsym RVB23=1
fi
if enabled MISALIGNED_NATIVE; then
    set -- "$@" --defsym MISALIGNED_NATIVE=1
fi
if enabled SV48; then
    set -- "$@" --defsym SV39=1 --defsym SV48=1
elif enabled SV39; then
    set -- "$@" --defsym SV39=1
fi
riscv64-linux-gnu-as "$@" -o "$build/smoke.o" "$(dirname "$0")/smoke.S"
# Keep ELF headers out of the load segment below the board's RAM base.
riscv64-linux-gnu-ld -n -Ttext=0x80000000 -e _start -o "$build/smoke.elf" "$build/smoke.o"

# Reaching the step limit alone also exits successfully on a guest trap.
if ! "$build/rviss" --steps 320 --log "$build/smoke.log" "$build/smoke.elf" > "$build/smoke.uart" ||
   ! printf OK | cmp - "$build/smoke.uart"; then
    cat "$build/smoke.log" >&2
    exit 1
fi
echo "RVISS UART: OK"
