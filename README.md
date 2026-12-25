# RVISS

RVISS is a RISC-V instruction set simulator written in C. It models a single
RV64 hart, including traps, address translation, and memory-mapped I/O.
You can run bare-metal programs, step through instructions, and compare
execution against Spike. RVISS models architectural behavior without
simulating pipeline timing.

The default build supports **RV64GC** in machine, supervisor, and user modes
(M/S/U). The hart resets in Bare mode and supports Sv39 paging. You can
enable Sv48, PMP, and additional ISA extensions at build time and choose
a board at run time.

[Quick start](#quick-start) · [Running programs](#running-programs) ·
[Build options](#build-options) · [Memory](#memory-and-paging) · [RVB23](#rvb23) ·
[Spike](#differential-testing-with-spike) · [Boards](#boards) ·
[Contributing](#contributing) · [License](#license)

## Quick start

These instructions target Ubuntu 24.04 on x86-64. You'll need Git and an
internet connection for the initial setup. Run all commands from the
repository root after cloning:

```sh
git clone https://github.com/yangyue2001/RVISS.git
cd RVISS
```

Install the [system packages](env/ubuntu.txt) and [development tools](env/requirements.txt)
used by CI:

```sh
sudo apt-get update
xargs -a env/ubuntu.txt sudo apt-get install -y --
python3 -m venv env/.venv
. env/.venv/bin/activate
python3 -m pip install -r env/requirements.txt
```

Build RVISS and run the included [smoke test](.github/smoke.S):

```sh
just setup
just smoke
```

`just setup` builds the dependencies and configures RVISS. `just smoke`
compiles the simulator, assembles and links the test as `build/default/smoke.elf`,
and runs it on the default board. If the UART sends exactly `OK`, the check prints:

```text
RVISS UART: OK
```

In a new shell, run `. env/.venv/bin/activate` to use the same tools.
For subsequent builds, run `just compile`. Use `just --list` to see the
available commands or `./build/default/rviss --help` for simulator options.

### Step through the first two instructions

Open the same image in the debugger:

```sh
./build/default/rviss build/default/smoke.elf
```

At the `(rviss)` prompt, enter:

```text
si 2
info r
x 0x80000000
q
```

The first instruction, `c.li t0, 7`, loads 7 into `t0`. The second,
`c.addi t0, -1`, subtracts 1. Both are 16-bit instructions, so `info r`
should show `t0` (`x5`) equal to `6` and the PC at `0x80000004`.
The `x` command displays memory at the physical address of the first
instruction. Use `q` to quit.

## Running programs

The [default board](src/machine/boards/minimal.json) has 256 MiB of RAM
starting at `0x80000000`, with the reset PC at the same address. RVISS loads
raw binaries at the RAM base and loads little-endian RV64 ELF segments at
their `PT_LOAD` physical addresses. **Execution starts at the board's reset
PC**, regardless of the ELF entry point. Link all loadable segments within
RAM and place your startup code at the reset PC.

To run a program in batch mode for up to 1,000 board ticks, replace
`program.elf` with your image:

```sh
just run --board src/machine/boards/minimal.json --steps 1000 program.elf
```

`just run` compiles RVISS and passes `-b` (batch mode). To use the debugger,
invoke `./build/default/rviss program.elf` without `-b` or `--steps`. Use `c`
to continue, `Ctrl+C` to pause (`PAUSED`), and `si 3` to advance three ticks.

<details>
<summary>Step counts, stop reasons, and exit codes</summary>

- `--steps N` limits board ticks, not retired instructions. Each tick
  samples inputs once and checks for interrupts before fetch. If `MRET`,
  `SRET`, or a CSR write enables a pending interrupt, the next tick can
  take it before the next instruction executes. Interrupt entry takes
  one tick and retires no instruction.
- `WFI` retires once. While the hart waits, `ticks` increases but `retired`
  does not. Guest counter writes and inhibit bits do not affect these
  statistics. The debugger reports both per-run and cumulative counts.
- `BUDGET_EXHAUSTED` means the simulator reached the tick limit. It does
  not tell you whether the guest passed a test. Only a board shutdown
  request produces `HALTED`. The bundled boards have no shutdown device.
- `si` and `x` reject negative numbers, overflow, and trailing junk.
  The `--log` file must not alias the image or board file, even through
  a hard link or symbolic link. Host UART I/O failures stop the run with `ERROR`.

| Exit code | Meaning |
| --- | --- |
| `0` | Normal exit, including reaching the tick limit |
| `1` | Invalid command line |
| `2` | Host error, such as a board, image, log, UART, or reference model failure |
| `3` | Mismatch during [differential testing](#differential-testing-with-spike) |

The simulated CPU handles guest exceptions and interrupts.

</details>

## Build options

Run `just menuconfig` to select [RISC-V features](src/target/riscv64/Kconfig)
such as Zba, Zicntr, Svinval, or a different memory access policy. Save the
configuration and run `just compile`. Ninja rebuilds only what changed.

Each build directory has its own configuration and compilation database.
`BUILD_DIR` defaults to `build/default`. For example, to try the
[extended configuration](.github/extended.config) alongside the default build:

```sh
BUILD_DIR=build/extended just configure -Dconfig=.github/extended.config
BUILD_DIR=build/extended just compile
```

| Task | Command |
| --- | --- |
| Set up a debug build | `BUILD_DIR=build/debug just configure --buildtype=debug` |
| Compile the debug build | `BUILD_DIR=build/debug just compile` |
| Build with LTO and assertions disabled | `just release` |
| Link the selected `compile_commands.json` at the repository root for clangd | `just compiledb` |
| Restore Kconfig defaults in a menu-based build | `just defconfig` |
| Clean Ninja outputs in the selected build directory | `just clean` |

<details>
<summary>Configuration files, optimization, and diagnostics</summary>

[Kconfig](Kconfig) defines options, defaults, and dependencies. Meson calls
Kconfiglib's `genconfig` to produce two files in each build directory:
`.config` selects sources for Meson, and `autoconf.h` supplies the same
`CONFIG_*` macros to the decoder, CSR handlers, MMU, and other C code.

`-Dconfig` accepts an absolute path or one relative to the repository root. Ninja
reconfigures the build when the fragment changes. Fragment builds do not
offer `menuconfig` or `defconfig`. To import a legacy Make configuration,
run `just configure` in a new build directory without `-Dconfig`, then
`KCONFIG_ALLCONFIG=.config just defconfig` and `just compile` with the same
`BUILD_DIR`. The build does not automatically read or overwrite a legacy
`.config` or `include/generated/` in the source tree.

Meson controls optimization, debug information, and link-time optimization
(LTO). The default is `debugoptimized`, with warnings treated as errors for
RVISS code. `just release` produces `build/release/rviss`. Use
`just release build/fast` to choose another output directory.

Development builds enable `Assert` by default. The **Debug** menu controls
assertions (`CONFIG_ASSERT`) and logging (`CONFIG_DEBUG`) independently.
With Meson's default `-Db_ndebug=if-release`, release builds ignore
assertions even if `CONFIG_ASSERT=y`. Disabled assertions evaluate neither
the condition nor the message arguments. Fatal internal errors still call
`panic`, and host errors still go to standard error.

Assertion failures include the file, line, function, condition, and a custom
message. Color is limited to terminals. Set `NO_COLOR=1` to disable it.

</details>

<details>
<summary>How dependencies are built and shared</summary>

`just setup` runs two steps:

1. `just deps build` uses West to fetch the revisions pinned in
   [deps/west.yml](deps/west.yml) into `install/repo/`. The
   [dependency recipes](deps/deps-build.just) run cJSON's CMake build and
   Berkeley SoftFloat's Makefile under `install/build/`, then install headers
   in `install/include/` and static libraries in `install/lib/`.
2. `just configure` runs Meson, which checks the installed files, resolves
   the Kconfig options, and generates the Ninja build files.

All configurations share `install/`. Once dependencies are installed, you
can configure a new build with `just configure` and compile offline. If you
change the dependency manifest or recipes, or need to restore missing files,
run `just deps build` (or `just deps`) followed by `just compile`.
Use `just --list deps` to list the dependency commands.

</details>

### Embed the core in another program

Use `-Dbuild_cli=false` to build just the RV64 hart and memory library.
This skips the board, devices, and Host, so cJSON and zstd are not required.
If your project already builds Berkeley SoftFloat with `SPECIALIZE_TYPE=RISCV`,
point `-Dsoftfloat_prefix` at the directory containing `include/softfloat/`
and `lib/libsoftfloat.a`. It defaults to RVISS's `install/`.

From the RVISS source root, set `prefix` to your project's dependency directory
and optionally pass its Kconfig fragment with `-Dconfig=/path/to/rviss.config`:

```sh
prefix="$PWD/install"
meson setup build/core --buildtype=release -Dbuild_cli=false \
    -Dsoftfloat_prefix="$prefix" --prefix="$prefix" --libdir=lib
meson compile -C build/core
meson install -C build/core
```

The install step copies `lib/librviss_core.a` and the matching headers to
`include/rviss/` under the prefix. Keep the generated `autoconf.h` with
these headers: the configuration determines the layout of `CpuState`.
The archive can be moved without its build directory. Link SoftFloat separately:

```sh
cc -std=gnu11 -I"$prefix/include/rviss" driver.c \
    -L"$prefix/lib" -lrviss_core -lsoftfloat -lm -o driver
```

See [CPU state and reset](include/cpu/cpu.h), [single stepping](include/cpu/step.h),
and [memory regions](include/memory/region.h) for the C interfaces.

Read the PC, privilege mode, registers, CSRs, and LR/SC reservation through
`hart->arch` (for example, `hart->arch.pc` and `hart->arch.gpr[10]`).
Supply time and interrupt levels through `hart->inputs` before calling
`riscv_step(hart)`. The WFI wait flag is `hart->wfi_sleep`.

The core keeps derived state in `hart->runtime`: PMP ranges, per-mode HPM
masks, software TLBs and decoded instructions, each only when enabled.
If a driver replaces `hart->arch` or edits executable memory, page tables,
memory mappings or their callbacks after execution has started, call
`cpu_rebuild_runtime(hart)` before resuming. This rebuilds the ranges and
masks and invalidates the caches. Guest CSR writes maintain them automatically.
Rebuild clients with the headers matching the core library.

## Memory and paging

RVISS resets in Bare mode (`satp.MODE=0`). Every build supports Sv39
(`MODE=8`), independently of the Linux preset. `CONFIG_RV_SV48` adds Sv48
(`MODE=9`). Writing an unsupported mode leaves the entire `satp` unchanged.

`CONFIG_RV_SOFT_TLB` is on by default. Each hart has a HostTLB with three
direct-mapped banks: 256 entries for instruction fetches, 4096 for loads
and 4096 for stores (about 132 KiB total on 64-bit hosts). A hit maps a
virtual page directly to live host RAM. The tag checks the effective
privilege and, for data, SUM and MXR. A load hit never grants write or
execute permission.

Only a full 4 KiB page with default memory attributes and direct RAM
access can be cached, even for superpages or Svnapot. On a miss, RVISS
checks translation and physical access permissions. If the requested
bytes are accessible but the whole page is not, the access still succeeds
without filling the HostTLB. MMIO, wrapped access directions, split
fetches, misaligned data accesses, atomics and cache-block operations
use the regular path. Disabling this option also disables the decoded
instruction cache and makes every paged access walk the page tables.

`CONFIG_RV_INSN_CACHE` defaults to on with the software TLB. Each hart
has 4096 direct-mapped entries (about 192 KiB) keyed by virtual PC and
privilege. The core checks interrupts before lookup. A hit skips fetch
and decode, including instruction translation and execute permission checks.
The handler still reads live registers. Only successful direct RAM fetches
within one page with default memory attributes qualify. Split fetches and
read callbacks always use the regular fetch path. After modifying code,
guest software must execute `FENCE.I` before relying on the new instructions.
This invalidates local decoded instructions without flushing the HostTLB.

RVISS invalidates all three banks and decoded instructions on the local hart for
`SFENCE.VMA`, `SINVAL.VMA`, accepted `satp` writes, changes to stored PMP
values, and changes to `menvcfg.PBMTE`. Ignored or unchanged PMP writes
do not flush the caches. RVISS does not track ASIDs or snoop ordinary
stores to page tables. The extra
flush on PMP updates is an implementation choice. M-mode software must
still execute `SFENCE.VMA x0, x0` after changing PMP settings.

With `CONFIG_RV_PMP=y`, all 16 PMP entries share one minimum region size.
Set `CONFIG_RV_PMP_GRANULARITY` in bytes to a power of two, starting at `4`
(the default). For example, `4096` aligns TOR bounds to 4 KiB and sets the
minimum NAPOT region to 4 KiB. Larger grains are independent of the page
size. Above 4 bytes, writes selecting NA4 select NAPOT instead.

Misaligned data accesses trap by default. To allow unaligned integer and
floating-point loads and stores in RAM, open the
[Misaligned RV64 data accesses](src/target/riscv64/mmu/Kconfig) menu and
select **Allow misaligned RAM loads and stores**.

<details>
<summary>Physical memory attributes, LR/SC reservations, and Svpbmt</summary>

RVISS groups physical regions into two classes: memory and MMIO. MMIO
accepts only naturally aligned loads and stores supported by the device.
Instruction fetches, page table walks, and atomic operations cannot target
MMIO. LR/SC, AMOs, and AMOCAS require natural alignment even in RAM.

A successful LR replaces the previous reservation with the starting physical
address and width (4 or 8 bytes). SC checks write permissions before matching
both fields. Two virtual aliases of the same physical location can therefore
pair, but remapping the same virtual address to a different physical page
breaks the match.

An SC that completes clears the reservation whether or not it writes. An SC
that traps leaves it intact. In this single-hart model, ordinary stores, AMOs,
AMOCAS, and `cbo.zero` leave the reservation intact even at the same address.
Guest software should not rely on SC succeeding after such an intervening write.

With Svpbmt enabled and `menvcfg.PBMTE=1`, RVISS applies the following policy
to RAM mappings:

| PBMT in the leaf PTE | Misaligned loads and stores | AMOs, including AMOCAS |
| --- | --- | --- |
| `00` (PMA) | As configured | Allowed |
| `01` (NC) | As configured | Denied |
| `10` (IO) | Denied | Denied |

LR/SC rules are unchanged. When misaligned accesses are configured to trap,
the address-misaligned exception takes precedence. Otherwise, a violation
of this policy raises an access fault. A store spanning two pages checks
both pages before writing. Nonzero PBMT values cause page faults when Svpbmt
is disabled or `PBMTE=0`. The reserved value `11` always causes a page fault.

</details>

## RVB23

Select **RVB23** (`CONFIG_RVB23=y`) in the RISC-V menu to enable the
RVB23S64 user and supervisor features together, or select individual
extensions as needed. To try the [RVB23 preset](.github/rvb23.config):

```sh
BUILD_DIR=build/rvb23 just configure -Dconfig=.github/rvb23.config
BUILD_DIR=build/rvb23 just smoke
```

The preset does not select Linux, PMP, Sv48, or Zacas. RVISS has not
undergone full RVB23 conformance testing.

<details>
<summary>Extensions, firmware requirements, and model limitations</summary>

The table shows what the preset adds to the base configuration. Option
names omit the `CONFIG_RV_` prefix.

| Options | Behavior |
| --- | --- |
| `B` (`ZBA`, `ZBB`, `ZBS`), `ZCB`, `ZFA` | Bit manipulation, additional compressed instructions, and floating-point operations. Enabling all three B subsets sets `misa.B`. |
| `ZICOND`, `ZIMOP`, `ZCMOP`, `ZAWRS` | Conditional zero, may-be-operations and their compressed forms, and wait on reservation set. |
| `ZIHINTPAUSE`, `ZIHINTNTL`, `ZICBOP` | Pause, non-temporal locality, and prefetch hints. RVISS performs no prefetch. |
| `ZICBOM`, `ZICBOZ` | Manage and zero 64-byte blocks. Zicbom enables CBIE and CBCFE in `menvcfg` and `senvcfg`; Zicboz enables CBZE. |
| `ZICNTR`, `ZIHPM` | Basic counters and performance counters 3–31. Event 1 counts retired instructions. Other event selectors do not count. |
| `MISALIGNED_NATIVE` | Misaligned RAM loads and stores (Zicclsm). MMIO and atomic access restrictions still apply. |
| `SVINVAL`, `SVNAPOT`, `SVPBMT` | Fine-grained invalidation, contiguous 64 KiB mappings, and page-based memory types controlled by `menvcfg.PBMTE`. |
| `SSTC`, `SSCOFPMF` | `stimecmp` and STIP, privilege filtering, `scountovf`, and counter overflow interrupt 13. |

Without Zihpm, machine-mode reads of `mhpmcounter3`–`mhpmcounter31` and
`mhpmevent3`–`mhpmevent31` return zero and writes have no effect. Accessing
`hpmcounter3`–`hpmcounter31` raises an illegal instruction exception, as
does probing the unimplemented `mstateen*`, `sstateen*`, `mtinst`, or `mtval2`
registers.

Several properties are built into the model:

- The hart executes instructions serially. RAM with default attributes supports
  instruction fetch, LR/SC, and AMOs (Ziccif, Ziccrse, Ziccamoa). Reservations
  cover an aligned 4- or 8-byte range (Za64rs).
- Cache blocks are 64 bytes (Zic64b). Management operations check access
  permissions without simulating a cache. `cbo.zero` writes to RAM. WRS can
  return immediately because the model does not simulate wait cycles.
- The baseline provides Zifencei, Bare, Sv39, hardware page table walks, and
  page faults when a required A or D bit is clear (Svbare, Ssccptr, Svade).
  It also provides direct trap entry, trap information, counter access controls,
  and a fixed 64-bit UXL (Sstvecd, Sstvala, Sscounterenw, Ssu64xl).

Firmware must configure `medeleg` to delegate U-mode ECALLs to S-mode and
leave S-mode ECALLs to M-mode. It must also grant the relevant permissions
through the `counteren` and `envcfg` registers.

Logical time advances by board ticks. Ordinary instructions take the same
guest time regardless of operand values. Host execution time has not been
verified to be data-independent, so RVISS does not advertise Zkt in the
device tree.

</details>

## Differential testing with Spike

RVISS can compare a bare-metal program against Spike and stop at the first
mismatch. Spike is optional. The default build neither downloads nor links it.

After the [quick start](#quick-start), use a C++20 compiler to build the
Spike reference and run the same smoke test:

```sh
xargs -a env/spike.txt sudo apt-get install -y --
BUILD_JOBS=4 just deps spike
BUILD_DIR=build/diff-spike just configure -Ddifftest=spike
BUILD_DIR=build/diff-spike just compile
./build/diff-spike/rviss --diff=spike --board src/machine/boards/minimal.json \
    --steps 320 build/default/smoke.elf
```

The default test deliberately attempts a write to a read-only CSR and a
misaligned UART store. Both should trap. The final line should read:

```text
RVISS vs spike: matched 320 steps (exceptions: 2)
```

With `--diff=spike`, the default board is [ram.json](src/machine/boards/ram.json),
which has no devices. The example selects `minimal.json` because the program
writes to the UART.

To debug a mismatch, omit `--steps` and `-b`. Use `si 10` to compare ten
ticks, then `c` to continue. Spike retains its state while paused. Both
models stop at the first mismatch. Use `info r` and `x ADDR` to inspect
RVISS state before quitting with `q`.

<details>
<summary>Building and updating the reference model</summary>

`just deps spike` fetches the pinned Spike revision through West, runs the
upstream build, and installs the headers and `libriscv.so` under
`install/refs/spike/`. Run it once and when updating Spike. To enable the
extended configuration, append `-Dconfig=.github/extended.config` to the
`just configure` command above.

For incremental builds and runs, use
`BUILD_DIR=build/diff-spike just difftest --steps 10000 program.bin`.
Omitting `--diff=spike` when invoking the binary runs RVISS on its own,
but this build still loads `libriscv.so` at startup.

</details>

<details>
<summary>What RVISS compares and where the comparison stops</summary>

- **Memory setup.** The RAM-only board uses Kconfig defaults (128 MiB at
  `0x80000000`). Other single-hart boards may include devices. RAM base and
  size must be 4 KiB aligned. Spike copies the loaded image once at startup.
  For ELF files, only file-backed ranges are copied, skipping gaps and
  zero-fill regions. Each simulator then fetches instructions and accesses
  its own RAM. Both start at the board's reset PC.
- **Time and interrupts.** `--steps N` requires a positive count and includes
  WFI waits. Both models receive the same time and interrupt levels and
  decide independently whether to take an interrupt before fetch. Each
  tick compares one result: retirement, exception, interrupt, or WFI wait.
  With Zicntr enabled, `rdtime` is executed and compared normally.
- **CPU state.** At reset and after each event, RVISS compares the PC,
  privilege mode, WFI state, integer and floating-point registers, `fcsr`,
  `minstret`, `mie`, `mip`, `mideleg`, the interrupt-enable and privilege
  stack fields in `mstatus`, and the M- and S-mode `epc`, `cause`, and `tval`
  registers.
- **RAM writes.** RVISS compares the physical address, length, and bytes of
  each write, including successful SCs, atomic writes, and `cbo.zero`.
  This catches an incorrect write even if the next instruction overwrites
  it. There is no RAM comparison on steps without writes or full scan at exit.
- **MMIO.** Only RVISS runs the devices. Each instruction may issue at most
  one naturally aligned scalar MMIO access. Spike must match the physical address,
  width, direction, and write data. RVISS supplies the read value and
  success or failure. This checks how the CPU accesses a device but cannot
  independently validate the device model.

Exit code `0` means the checked events matched, not that the guest test
passed. A mismatch (`3`) reports the step, the PC before the event, and
the first differing state or memory operation. For example, reading
`marchid` may expose different implementation IDs.

Invalid arguments return `1`. Loading failures, reference errors, and cases
where comparison cannot continue return `2`. In particular, execution cannot
continue at a physically addressed trap vector outside RAM. Differential
testing excludes `--uart-stdin` and `--dump-dts` and is not a Linux boot test.

</details>

## Boards

Kconfig selects the device models to compile. At run time, `--board FILE`
selects a JSON file that describes the memory map, device instances, and
interrupt wiring. Start with [minimal.json](src/machine/boards/minimal.json)
or see [gcpt-xiangshan.json](src/machine/boards/gcpt-xiangshan.json) for
a different address layout.

<details>
<summary>Example: connect two UARTs to the PLIC and use the second as the console</summary>

```json
{
  "name": "dual-uart",
  "harts": 1,
  "timebase_hz": 10000000,
  "ram_base": "0x80000000",
  "ram_size": "0x10000000",
  "reset_pc": "0x80000000",
  "console": "uart1",
  "devices": [
    {"type": "clint", "id": "clint", "base": "0x02000000"},
    {"type": "plic", "id": "plic", "base": "0x0c000000"},
    {"type": "uart16550", "id": "uart0", "base": "0x10000000", "irq": 10},
    {"type": "uart16550", "id": "uart1", "base": "0x10001000", "irq": 11}
  ]
}
```

- **Board.** `name` and `devices` are required. Use an empty array for a
  board without devices. `harts` defaults to 1, the only supported value.
  Missing RAM settings fall back to Kconfig. The reset PC defaults to
  the RAM base plus the reset offset and must be 2-byte aligned.
- **Devices.** Each device needs a `type` and `base`. An optional `id` must
  be unique on the board. Each model defines its MMIO region size. Regions
  must not overlap. A board can have one CLINT, one PLIC, and up to eight UARTs.
- **Interrupts.** Each connected `irq` must have a unique PLIC source number
  from 1 to 31. Omit it or set it to 0 to leave the device disconnected.
  The CLINT and PLIC connect directly to the hart.
- **Console.** `console` selects a UART by `id` and defaults to the first
  UART. Only the console writes to host standard output. To read host
  standard input, use `--uart-stdin` in batch mode.
- **Time.** `timebase_hz` defaults to 10,000,000 Hz. Each board tick,
  including a WFI wait, advances devices and increments the CLINT's `mtime`.
  When enabled, `rdtime` and Sstc use the same writable `mtime`, or the
  cumulative tick count if there is no CLINT. Writing `mtime` does not
  change the tick count.
- **UART layout.** `clock_hz` defaults to 3,686,400 Hz and determines baud
  rate and receive timeout calculations. All UARTs use the board's tick.
  `reg_shift` defaults to 0. Register spacing and access width are
  both `1 << reg_shift` bytes.

</details>

### Export a device tree

`--dump-dts` checks the memory map and interrupt wiring as it would at
startup, writes the device tree source to standard output, and exits:

```sh
./build/default/rviss --board src/machine/boards/minimal.json --dump-dts
```

The CPU node lists the RV64GC baseline and the instruction and CSR extensions
enabled at build time. It reports block sizes for Zicbom, Zicbop, and Zicboz
when enabled. `mmu-type` reports the highest supported paging mode (Sv39 by
default, Sv48 if enabled), independent of the current `satp.MODE`.

## Contributing

[Open an issue](https://github.com/yangyue2001/RVISS/issues/new/choose)
to report a bug or suggest a feature. For bugs, include the commands needed
to reproduce the problem and the first unexpected output.

The [contributing guide](CONTRIBUTING.md) (in Chinese) covers branch setup,
local CI checks, pull requests, and how to add instructions and CSRs.

## License

RVISS source code is licensed under the [Mulan PSL v2](LICENSE)
(`MulanPSL-2.0`). The documentation uses [CC BY 4.0](LICENSES/CC-BY-4.0.txt).
The auxiliary files identified in [REUSE.toml](REUSE.toml) use the
[Unlicense](LICENSES/Unlicense.txt).

Third-party dependencies retain their upstream licenses. After `just deps`,
see `install/repo/cJSON/LICENSE` (MIT) and
`install/repo/berkeley-softfloat-3/COPYING.txt` (BSD-3-Clause).
After `just deps spike`, see `install/repo/spike/LICENSE` and
`install/repo/spike/berkeley-softfloat-3/COPYING.txt`.
For `libzstd`, see the license notices in your system package.

```text
Copyright (c) 2026 ECOS Team <ecos-all@ict.ac.cn>
RVISS is licensed under Mulan PSL v2.
You can use this software according to the terms and conditions of the Mulan PSL v2.
You may obtain a copy of Mulan PSL v2 at:
         http://license.coscl.org.cn/MulanPSL2
THIS SOFTWARE IS PROVIDED ON AN "AS IS" BASIS, WITHOUT WARRANTIES OF ANY KIND,
EITHER EXPRESS OR IMPLIED, INCLUDING BUT NOT LIMITED TO NON-INFRINGEMENT,
MERCHANTABILITY OR FIT FOR A PARTICULAR PURPOSE.
See the Mulan PSL v2 for more details.
```
