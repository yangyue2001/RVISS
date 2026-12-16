# RVISS

RVISS 是用 C 编写的单 hart RV64 指令集模拟器。它以解释方式运行 RISC-V
程序，建模寄存器、异常、地址翻译和内存映射设备。可以用它观察一条压缩指令
如何执行，也可以让裸机程序通过 CLINT 触发中断，检查陷阱入口处的状态。

默认配置包含 RV64GC、M/S/U 特权级和 Bare 地址访问。Sv39、PMP、位操作及
部分 Z 扩展可通过 Kconfig 启用。RVISS 关注指令的架构效果，不模拟流水线时序。

## 第一次运行

RVISS 使用当前终端里的工具。Linux x86-64 上需要 GCC、Make、Git、Just、
CMake、pkg-config、libzstd 开发包、West、Meson（≥ 1.1）、Ninja 和
能导入 Kconfiglib 的 Python 3。已有这些工具的系统或开发环境可以直接构建。

以 Ubuntu 24.04 为例，若要用 pip 准备构建工具，在仓库根目录执行一次：

```sh
sudo apt-get update
sudo apt-get install build-essential git just cmake pkg-config libzstd-dev python3-venv
python3 -m venv .venv
. .venv/bin/activate
python3 -m pip install -r requirements.txt
```

[requirements.txt](requirements.txt) 提供 CI 使用的工具版本。选择虚拟环境时，
每次打开新终端先执行 `. .venv/bin/activate`。已有 `.venv` 可直接激活复用。

准备好工具后，在仓库根目录构建：

```sh
just compile
./build/default/rviss --help
```

首次执行 `just compile` 会自动准备依赖、配置项目并编译。首次获取依赖需要联网。
如需在编译前调整配置，可以先执行 `just setup`，它只做前两步：

1. `just deps` 用 West 按 [deps/west.yml](deps/west.yml) 同步源码到 `install/repo/`。
2. `just configure` 用 Meson 读取 Kconfiglib 生成的配置，写出 Ninja 构建规则。

`just compile` 由 Ninja 按需调用 [SoftFloat 的 Makefile](deps/softfloat/meson.build)
和 [cJSON 的 CMake](deps/cjson/meson.build)，再把两个静态库链接进 RVISS。
日常编译可离线执行。修改 `deps/west.yml` 后先运行 `just deps` 同步版本；
只改构建规则时直接运行 `just compile`。用 `just --list` 查看所有命令。

## 配置和增量构建

[Kconfig](Kconfig) 及其子文件定义选项、默认值和依赖关系。
Meson 调用 Kconfiglib 的 `genconfig`，在每个构建目录生成两份配置输出：

- `.config` 供 Meson 选择编译哪些源文件。
- `autoconf.h` 供 C 代码读取 `CONFIG_*` 宏。

用 `just menuconfig` 选择设备和指令扩展，保存后执行 `just compile` 即可同步配置。
各构建目录的 `compile_commands.json` 也相互独立。
优化、调试信息和 LTO 由 Meson 控制。默认是 `debugoptimized`，RVISS 代码的警告视为错误。

```sh
just menuconfig
just compile
BUILD_DIR=build/debug just configure --buildtype=debug
BUILD_DIR=build/release just configure --buildtype=release -Db_lto=true
BUILD_DIR=build/extended just configure -Dconfig=.github/extended.config
BUILD_DIR=build/extended just compile
```

`BUILD_DIR` 默认为 `build/default`。各配置共享 `install/repo/` 中的源码，
第三方库分别生成在各自的 `$BUILD_DIR/deps/` 下。
`just clean` 只清理所选构建目录的 Ninja 产物，`just defconfig` 恢复默认配置。
`-Dconfig` 指定的片段相对于源码根目录，修改片段后 Ninja 会自动重新配置。
该模式下不提供菜单。想在旧 Make 配置上继续调整，可在一个新建的本地配置目录
执行 `KCONFIG_ALLCONFIG=.config just defconfig` 一次，再执行 `just compile`。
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
要生成固定 Linux 启动配置的 DTB，先构建扩展组，并安装 `dtc` 和 `fdtget`
（Ubuntu 软件包 `device-tree-compiler`）：

```sh
BUILD_DIR=build/extended just configure -Dconfig=.github/extended.config
BUILD_DIR=build/extended just compile
./build/extended/rviss --board src/machine/boards/minimal.json --dump-dts
python3 tools/linux/build.py --dtb-only
```

最后一条命令写入 `build/linux/dtb/`，包含固定板卡 JSON、带启动参数的 DTS 和 DTB。
该步骤不编译或启动 Linux。完整固件构建另需本地源码及 `configs/linux/`
下的配置片段。[运行脚本](tools/linux/run_rviss.py) 优先使用固件工件中的板卡副本。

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
