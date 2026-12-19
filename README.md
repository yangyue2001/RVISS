# RVISS

RVISS 是用 C 编写的单 hart RV64 指令集模拟器。它以解释方式运行 RISC-V
程序，建模寄存器、异常、地址翻译和内存映射设备。可以用它观察一条压缩指令
如何执行，也可以让裸机程序通过 CLINT 触发中断，检查陷阱入口处的状态。

默认配置包含 RV64GC、M/S/U 特权级和 Bare 地址访问。Sv39、Sv48、PMP、位操作及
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
分页默认关闭。Linux 配置选择 Sv39；单独启用 Sv48 会自动包含 Sv39。
客户机通过 `satp.MODE` 切换已编入的模式，写入不支持的模式会保留整个 `satp`。

“地址翻译、内存保护与访存 → RV64 数据非对齐访问”默认选择抛出非对齐异常。
选择“允许 RAM 非对齐读写”后，普通整数和浮点访存可在 RAM 中非对齐读写。
物理区域属性（PMA）固定为 Memory 和 MMIO 两类。MMIO 只接受设备支持的
自然对齐普通读写，禁止取指、页表遍历和原子访问。LR/SC、AMO、AMOCAS
在 RAM 中也要求自然对齐。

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
`just release` 在独立的 `build/release/` 目录配置并编译性能版，显式启用
`--buildtype=release -Db_lto=true`，生成 `build/release/rviss`。
也可以用 `just release build/fast` 指定性能版目录。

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
宿主输入错误报告 `ERROR`。只有板级关机请求才产生 `HALTED`；
当前内置板卡没有关机设备，裸机程序可用 `--steps` 限制运行时间。

RVISS 正常退出时返回 `0`，命令行参数错误返回 `1`，宿主错误（例如板卡或镜像加载失败、
无法打开日志、串口输入失败）返回 `2`。客户机的同步异常和中断由模拟的 CPU 处理。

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
- 每个设备必填 `type`、`base`。可选的 `id` 在板内唯一。MMIO 大小由设备模型决定，
  区域不能重叠。每块板最多一个 CLINT、一个 PLIC、八路 UART。
- `irq` 是 PLIC 源号，1..31 内独占；省略或 0 表示不接线。CLINT 和 PLIC 直连 hart。
- `console` 引用 UART 的 `id`，省略时使用清单中的第一路。仅控制台连接宿主
  标准输出，批处理模式加 `--uart-stdin` 才读取标准输入。
- `timebase_hz` 是 `mtime` 频率，默认 10000000。UART 的 `clock_hz` 默认
  3686400；`reg_shift` 默认 0，寄存器间距和访问宽度为 `1 << reg_shift` 字节。

## 导出设备树

`--dump-dts` 复用启动时的映射和接线检查，将设备树源码写到标准输出后退出。
CPU 节点以 RV64GC 为基线，按配置声明 Zicntr。`mmu-type` 报告构建支持的
最高分页模式（Sv39 或 Sv48），只支持 Bare 时省略该属性。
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
