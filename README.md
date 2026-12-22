# RVISS

RVISS 是用 C 编写的单 hart RV64 指令集模拟器。它以解释方式运行 RISC-V
程序，建模寄存器、异常、地址翻译和内存映射设备。可以用它观察一条压缩指令
如何执行，也可以让裸机程序通过 CLINT 触发中断，检查陷阱入口处的状态。

RVISS 固定支持 RV64GC、M/S/U 特权级、Bare 和 Sv39。Sv48、PMP、位操作及
部分 Z 扩展可通过 Kconfig 启用。RVISS 关注指令的架构效果，不模拟流水线时序。

## 第一次运行

开发环境集中在 [env/](env/)。本地和 CI 使用同一份[系统包清单](env/ubuntu.txt)
和[工具版本](env/requirements.txt)。在 Ubuntu 24.04 x86-64 上，进入仓库根目录执行：

```sh
sudo apt-get update
xargs -a env/ubuntu.txt sudo apt-get install -y --
python3 -m venv env/.venv
. env/.venv/bin/activate
python3 -m pip install -r env/requirements.txt
```

每次打开新终端先执行 `. env/.venv/bin/activate`。已有相应工具的 Linux 环境
可以直接使用这些命令。已有依赖时，切换开发环境后可用 `just configure` 更新 Meson 配置。

准备好工具后，在仓库根目录构建：

```sh
just setup
just compile
./build/default/rviss --help
```

`just setup` 依次执行两步，首次获取依赖需要联网：

1. `just deps build`：[依赖模块](deps/deps-build.just) 用 West 按 [清单](deps/west.yml) 同步源码到
   `install/repo/`，在 `install/build/` 中调用 cJSON 的 CMake 和 SoftFloat 的 Makefile，
   将头文件和静态库分别安装到 `install/include/` 和 `install/lib/`。
2. `just configure`：Meson 检查已安装的头文件和库，读取 Kconfiglib 生成的配置，
   生成 RVISS 的 Ninja 构建规则。

日常开发只需 `just compile`，由 Ninja 增量编译 RVISS，可以离线执行。
更新依赖清单或构建规则、需要补齐安装文件时，显式执行 `just deps build`（简写 `just deps`），
再运行 `just compile`。已有依赖时，新建构建目录只需先执行 `just configure`。
用 `just --list` 查看常用命令。

## 配置和增量构建

[Kconfig](Kconfig) 及其子文件定义选项、默认值和依赖关系。
Meson 调用 Kconfiglib 的 `genconfig`，在每个构建目录生成两份配置输出：

- `.config` 供 Meson 选择编译哪些源文件。
- `autoconf.h` 供指令、CSR 和 MMU 等模块共享同一组 `CONFIG_*` 宏。

用 `just menuconfig` 进入 [RISC-V 菜单](src/target/riscv64/Kconfig)，
可分别选择非特权指令（如 Zba）、CSR（如 Zicntr）、特权扩展（如 Svinval）和访存能力。
复位时 `satp.MODE=0`（Bare）。所有构建都支持 Sv39（`MODE=8`），无需选择 Linux 配置。
启用 `CONFIG_RV_SV48` 可额外使用 Sv48（`MODE=9`）。写入不支持的模式会保留整个 `satp`。

“地址翻译、内存保护与访存 → RV64 数据非对齐访问”默认选择抛出非对齐异常。
选择“允许 RAM 非对齐读写”后，普通整数和浮点访存可在 RAM 中非对齐读写。
物理区域属性（PMA）固定为 Memory 和 MMIO 两类。MMIO 只接受设备支持的
自然对齐普通读写，禁止取指、页表遍历和原子访问。LR/SC、AMO、AMOCAS
在 RAM 中也要求自然对齐。

在当前单 hart 模型中，成功的 LR 记录物理起始地址和访问宽度（4 或 8 字节），
替换上一次保留。SC 先检查写权限，再精确匹配物理地址和宽度。两个虚拟地址指向
同一物理位置时可以配对；同一虚拟地址改映到其他物理页后则不能配对。
正常完成的 SC 无论是否写入都清除保留，触发异常的 SC 保留原状态。
本 hart 的普通写入、AMO、AMOCAS 和 `cbo.zero` 即使写到同一地址也不清除保留。
这是 RVISS 的实现选择，客户机程序不应依赖插入这些写入后 SC 仍能成功。

启用 Svpbmt 并设置 `menvcfg.PBMTE=1` 后，RVISS 对 RAM 映射采用以下策略：

| 叶子 PTE 的 PBMT | 普通非对齐读写 | AMO（含 AMOCAS） |
| --- | --- | --- |
| `00`（PMA） | 按配置 | 允许 |
| `01`（NC） | 按配置 | 禁止 |
| `10`（IO） | 禁止 | 禁止 |

这些限制不改变 LR/SC 的规则。配置为非对齐陷阱时，地址非对齐异常优先。
否则，违反上述策略会触发访问错误；跨页写入会先检查两页。
未启用 Svpbmt 或 `PBMTE=0` 时使用非零 PBMT，以及使用保留编码 `11`，都会触发页错误。

保存后执行 `just compile` 即可同步配置。
各构建目录的 `compile_commands.json` 也相互独立。
优化、调试信息和 LTO 由 Meson 控制。默认是 `debugoptimized`，RVISS 代码的警告视为错误。
`just release` 在独立的 `build/release/` 目录编译性能版，启用 LTO 并关闭断言，
生成 `build/release/rviss`。
也可以用 `just release build/fast` 指定性能版目录。

开发构建默认开启 `Assert`。可在 `just menuconfig` 的 Debug 菜单中分别关闭
断言（`CONFIG_ASSERT`）和日志（`CONFIG_DEBUG`）。Meson 默认使用
`-Db_ndebug=if-release`，因此 Release 即使配置了 `CONFIG_ASSERT=y` 也不会执行断言。
关闭断言后，条件和消息参数都不求值。不可恢复的内部错误仍会触发 `panic`，
宿主错误仍写入标准错误。断言失败会显示文件、行号、函数、条件和自定义消息；
颜色仅用于终端，设置 `NO_COLOR=1` 可关闭。

```sh
just menuconfig
just compile
BUILD_DIR=build/debug just configure --buildtype=debug
just release
BUILD_DIR=build/extended just configure -Dconfig=.github/extended.config
BUILD_DIR=build/extended just compile
```

`BUILD_DIR` 默认为 `build/default`。不同配置共享 `install/` 下的第三方库，
切换配置不需要重新编译它们。
`just clean` 只清理所选构建目录的 Ninja 产物，`just defconfig` 恢复默认配置。
`-Dconfig` 指定的片段相对于源码根目录，修改片段后 Ninja 会自动重新配置。
该模式下不提供菜单。想在旧 Make 配置上继续调整，先用 `just configure` 创建未指定
`-Dconfig` 的构建目录，执行 `KCONFIG_ALLCONFIG=.config just defconfig` 一次，再执行 `just compile`。
仓库根目录的旧 `.config` 和 `include/generated/` 不会被自动读取或覆盖。

## RVB23 功能配置

在 `just menuconfig` 的 RISC-V 菜单中勾选 `RVB23`
（`CONFIG_RVB23=y`），即可同时启用 RVB23S64 的用户态和监管态功能。
也可以只勾选需要的独立扩展。使用[预设片段](.github/rvb23.config)构建：

```sh
BUILD_DIR=build/rvb23 just configure -Dconfig=.github/rvb23.config
BUILD_DIR=build/rvb23 just smoke
```

相对默认配置的增量如下，表中开关省略共同前缀 `CONFIG_RV_`：

| 开关 | 功能 |
| --- | --- |
| `B`（`ZBA`、`ZBB`、`ZBS`）、`ZCB`、`ZFA` | 位操作、额外压缩指令与浮点指令；完整 B 反映到 `misa.B` |
| `ZICOND`、`ZIMOP`、`ZCMOP`、`ZAWRS` | 条件置零、MOP、压缩 MOP、等待 LR 保留集 |
| `ZIHINTPAUSE`、`ZIHINTNTL`、`ZICBOP` | 暂停、非时间局部性及预取提示，不触发实际预取 |
| `ZICBOM`、`ZICBOZ` | 64 字节块管理和清零；分别控制 `menvcfg/senvcfg` 的 CBIE、CBCFE 和 CBZE |
| `ZICNTR`、`ZIHPM` | 基础计数器和 3–31 号性能计数器；事件 1 统计退休指令，其他选择值不计数 |
| `MISALIGNED_NATIVE` | RAM 支持普通非对齐读写（Zicclsm），不放宽 MMIO 或原子操作的限制 |
| `SVINVAL`、`SVNAPOT`、`SVPBMT` | 细粒度失效、64 KiB 连续页和受 `menvcfg.PBMTE` 控制的页内存类型 |
| `SSTC`、`SSCOFPMF` | `stimecmp` 与 STIP；计数特权过滤、`scountovf` 和 13 号溢出中断 |

未开启 Zihpm 时，M 态读 `mhpmcounter3–31` 和 `mhpmevent3–31` 得到零，
写入无效，访问 `hpmcounter3–31` 触发非法指令异常。未实现的 `mstateen*`、
`sstateen*`、`mtinst` 和 `mtval2` 同样触发非法指令异常，便于固件探测。

部分要求由模型直接保证，无单独开关。单 hart 串行执行时，默认属性的 RAM 支持取指、
LR/SC 和 AMO（Ziccif、Ziccrse、Ziccamoa），LR 保留范围是对齐的 4 或 8 字节
（Za64rs）。缓存块大小固定为 64 字节（Zic64b）。管理操作检查访问权限，
不模拟缓存；`cbo.zero` 实际写入 RAM。WRS 可立即返回，不模拟等待周期。

RVB23 复用基线的 Zifencei、Bare、Sv39、硬件页表读取和缺 A/D 位时报页故障的策略
（Svbare、Ssccptr、Svade），以及 Direct 陷阱入口、异常信息、计数器授权和
固定的 64 位 UXL（Sstvecd、Sstvala、Sscounterenw、Ssu64xl）。
固件仍须设置 `medeleg`（U 态 ECALL 委托给 S，S 态 ECALL 交给 M）、
`counteren` 和 `envcfg` 等运行权限。预设不自动选中 Linux、PMP、Sv48 或 Zacas。

模型按步推进逻辑时间，普通指令的客体计时不依赖操作数。未验证宿主执行耗时的
数据无关性，不在设备树中声明 Zkt，也未做完整的 RVB23 合规认证。

## 运行自己的程序

[默认板](src/machine/boards/minimal.json) 在 `0x80000000` 映射 256 MiB RAM，
复位 PC 从 RAM 起点开始。裸二进制从 RAM 基址装入。小端 RV64 ELF 按
`PT_LOAD` 的物理地址装入，ELF 入口不会覆盖板卡复位 PC。链接时应确保
所有加载段都在 RAM 内，启动代码位于复位地址。

```sh
just run --board src/machine/boards/minimal.json --steps 1000 program.elf
```

`--steps N` 最多推进 N 个板级逻辑 tick。默认日志中的 `ticks` 是推进的逻辑时间，
`retired` 是正常退休的指令数。WFI 指令本身会退休，随后等待时只增加 `ticks`。
这些统计不受客户机修改计数器或禁止计数的影响。

批处理用完预算会报告 `BUDGET_EXHAUSTED`，退出码为 0，仅表示完成了指定步数。
不加 `-b` 和 `--steps` 进入调试器。`c` 连续运行，`Ctrl+C` 暂停并返回提示符
（`PAUSED`），`si 3` 再推进三个 tick。交互日志分别显示本次和累计统计。
`si` 和 `x` 拒绝负数、溢出和尾随的无效字符。`--log` 不能与镜像或板卡配置
指向同一文件，包括通过硬链接或符号链接引用的文件。
串口宿主读写错误报告 `ERROR`。只有板级关机请求才产生 `HALTED`；
当前内置板卡没有关机设备，裸机程序可用 `--steps` 限制运行时间。

RVISS 正常退出时返回 `0`，命令行参数错误返回 `1`，宿主错误（例如板卡或镜像加载失败、
无法写入日志、串口读写失败）返回 `2`。客户机的同步异常和中断由模拟的 CPU 处理。

## 用 Spike 对拍裸机程序

`rviss --diff=spike` 用 Spike 检查 RVISS 的每一步执行结果。普通 `just setup`
不下载 Spike。完成基础环境和依赖安装后，用支持 C++20 的编译器构建：

```sh
xargs -a env/spike.txt sudo apt-get install -y --
BUILD_JOBS=4 just deps spike
BUILD_DIR=build/diff-spike just configure -Ddifftest=spike
BUILD_DIR=build/diff-spike just compile
./build/diff-spike/rviss --diff=spike --steps 10000 program.elf
```

`just deps spike` 按 West 清单拉取 Spike，调用上游构建系统，将头文件和
`libriscv.so` 安装到 `install/refs/spike/`。只在首次使用或更新 Spike 时执行。
选用扩展配置时，给上述 `just configure` 追加 `-Dconfig=.github/extended.config`。
日常可用 `BUILD_DIR=build/diff-spike just difftest --steps 10000 program.bin`
增量编译并运行。去掉 `--diff=spike`，同一个 `rviss` 即按普通模式运行；
这个构建仍在启动时动态链接 `libriscv.so`。默认构建不依赖 Spike。

不带 `--steps` 和 `-b` 时进入原有调试器。可以先用 `si 10` 对拍 10 步，
再用 `c` 继续。暂停期间 Spike 保持当前状态。首次寄存器或 PC 等状态出现差异时，
两边停止执行，仍可用 `info r` 和 `x 地址` 查看 RVISS 现场，按 `q` 退出。

对拍默认使用[纯 RAM 板](src/machine/boards/ram.json)，从 Kconfig 读取内存布局
（默认从 `0x80000000` 开始，128 MiB）。也可用 `--board` 指定带设备的单 hart
板卡，RAM 基址和大小需按 4 KiB 对齐。Spike 只在初始化时复制已装载的镜像。
ELF 按实际装入的文件数据区间复制，跳过段间空洞和纯零填充区。
之后双方独立取指、读写各自的 RAM。ELF 入口不会覆盖板卡复位 PC。

比如，在带 CLINT、PLIC 和 UART 的板卡上运行：

```sh
./build/diff-spike/rviss --diff=spike --board src/machine/boards/minimal.json --steps 10000 program.elf
```

- `--steps N` 取正整数，按板级 tick 计数，包括 WFI 等待。两边使用相同的时间和中断线电平，
  各自判断是否进入中断。若指令退休后立即进入中断，在同一 tick 内分两次比较。
  开启 Zicntr 时，`rdtime` 也正常执行和比较。
- 只有 RVISS 运行外设。对拍支持每条指令至多一次自然对齐的标量 MMIO 读写。
  Spike 的请求须匹配物理地址、宽度、方向及写入数据，读数据和访问成败由 RVISS 提供。
  因此能验证 CPU 对外设的访问，但不能独立验证设备模型本身。
- 复位和每个事件后比较 PC、特权级、WFI 等待状态、全部整数和浮点寄存器、
  `fcsr`、`minstret`、`mie`、`mip`、`mideleg`、`mstatus` 的中断使能与特权栈，
  以及 M/S 的 `epc`、`cause`、`tval`。
- 每次实际写入 RAM 时，核对物理地址、写入长度和数据，包括成功的 SC、原子写入和
  `CBO.ZERO`。没有写入时不读 RAM 做比较，退出时也不扫描内存。
  即使下一条指令会覆盖同一地址，也能在第一次写错时停下。
- 退出码 `0` 表示上述范围内一致，不表示客户机测试通过。`3` 表示差异，报告首次
  差异的步号、执行前 PC 以及不一致的寄存器或访存信息。
  例如读取 `marchid` 会暴露两种实现的 ID 差异。
- 退出码 `1` 表示参数错误，`2` 表示装载、参考模型错误或无法继续对拍。
  在物理寻址下，陷阱入口不在 RAM 内时不能继续执行。对拍不接受 `--uart-stdin`
  或 `--dump-dts`，不用于 Linux 启动验收。

## 用 JSON 描述板卡

Kconfig 决定编入哪些设备模型，`--board` 指定运行时的实例和接线。
可以从 [minimal.json](src/machine/boards/minimal.json) 修改，或参考
[另一种地址布局](src/machine/boards/gcpt-xiangshan.json)。例如，下面两路 UART
分别接到 PLIC 的 10、11 号源，控制台使用第二路：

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

- `name` 和 `devices` 必填。无设备时用空数组。当前 `harts` 只接受 1，省略时也是 1。
  省略内存参数时采用 Kconfig 默认值，复位 PC 默认为 RAM 基址加复位偏移。
  复位 PC 必须按 2 字节对齐。
- 每个设备必填 `type`、`base`。可选的 `id` 在板内唯一。MMIO 大小由设备模型决定，
  区域不能重叠。每块板最多一个 CLINT、一个 PLIC、八路 UART。
- `irq` 是 PLIC 源号，1..31 内独占；省略或 0 表示不接线。CLINT 和 PLIC 直连 hart。
- `console` 引用 UART 的 `id`，省略时使用清单中的第一路。仅控制台连接宿主
  标准输出，批处理模式加 `--uart-stdin` 才读取标准输入。
- `timebase_hz` 是全板逻辑时钟的频率，默认 10000000。每个 tick（含 WFI 等待）
  推进一次设备，CLINT 的 `mtime` 加一。启用相应扩展时，`rdtime` 和 Sstc
  共用可写的 `mtime`，没有 CLINT 时直接使用累计 tick 数。写 `mtime` 不改变累计统计。
- UART 的 `clock_hz` 默认 3686400，用于波特率和接收超时换算，不单独调度。
  `reg_shift` 默认 0，寄存器间距和访问宽度
  为 `1 << reg_shift` 字节。

## 导出设备树

`--dump-dts` 复用启动时的映射和接线检查，将设备树源码写到标准输出后退出。
CPU 节点以 RV64GC 为基线，按构建配置列出指令与 CSR 扩展，并为启用的
Zicbom、Zicbop、Zicboz 分别声明块大小。`mmu-type` 报告构建支持的
最高分页模式（默认 Sv39，启用 Sv48 时为 Sv48），与当前 `satp.MODE` 无关。
例如，导出默认板卡的 DTS：

```sh
./build/default/rviss --board src/machine/boards/minimal.json --dump-dts
```

## 参与开发

代码风格、提交约定和 CI 的本地复现见[贡献指南](CONTRIBUTING.md)。

## 许可证

RVISS 自有源码采用[木兰宽松许可证第 2 版](LICENSE)（`MulanPSL-2.0`）。
文档采用 [CC BY 4.0](LICENSES/CC-BY-4.0.txt)，[REUSE.toml](REUSE.toml)
中列出的辅助文件采用 [Unlicense](LICENSES/Unlicense.txt)。

外部依赖保留上游许可。`just deps` 后可在 `install/repo/` 下查阅
cJSON 的 `cJSON/LICENSE`（MIT）和 Berkeley SoftFloat 的
`berkeley-softfloat-3/COPYING.txt`（BSD-3-Clause）。
可选参考模型的许可见 `spike/LICENSE` 和 `spike/berkeley-softfloat-3/COPYING.txt`。
宿主提供的 `libzstd` 以系统软件包中的许可声明为准。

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
