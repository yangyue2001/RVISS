#!/usr/bin/env bash
# Each guest loops at pass or fail. Both loops exit rviss normally at --steps.
set -euo pipefail

rviss=$1
out=$2
cross=${CROSS_COMPILE:-riscv64-linux-gnu-}
mkdir -p "$out"

run() {
  local name=$1 steps=$2 elf="$out/$1.elf" log="$out/$1.log" pass
  "${cross}as" -march=rv64gc -mabi=lp64d -o "$out/$name.o" "tests/$name.S"
  # Keep the ELF headers out of the first load segment below the RAM base.
  "${cross}ld" -N -Ttext=0x80000000 -o "$elf" "$out/$name.o"
  pass=$("${cross}nm" "$elf" | awk '$3 == "pass" {print $1}')
  if [[ ! $pass =~ ^[[:xdigit:]]{16}$ ]]; then
    echo "$elf: expected one pass symbol" >&2
    exit 1
  fi
  if ! timeout 10s "$rviss" -b --steps "$steps" "$elf" >"$log" 2>&1 ||
     ! grep -q "steps = $steps$" "$log" ||
     ! grep -q "stop reason: STOPPED, pc = 0x$pass$" "$log"; then
    cat "$log" >&2
    echo "FAIL $name (expected PC 0x$pass after $steps steps)" >&2
    exit 1
  fi
  echo "PASS $name (PC 0x$pass)"
}

run typed_operands 256
run rvc_decode 256
run standalone_irq 64
run standalone_async_irq 64
