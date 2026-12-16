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

用 `--board` 选择运行时设备及地址，板上设备须已编入模拟器。
`console` 指定控制台 UART 的 `id`，省略时选择 `devices` 清单中的第一路
`uart16550`。只有控制台输出到宿主标准输出。
批处理模式加 `--uart-stdin` 时，标准输入也只送到这一路。其他串口仍可独立
访问寄存器、回环和触发中断。

[Linux 启动脚本](tools/linux/run_rviss.py) 默认使用 `build/extended/rviss`，
也可用 `--rviss` 指定其他启用 Linux 配置的构建。启动镜像需要单独准备。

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
