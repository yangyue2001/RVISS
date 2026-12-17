# 参与 RVISS 开发

先按 [README](README.md) 构建模拟器。修改指令或访存前，可以从
[单步执行入口](src/target/riscv64/step.c) 追踪译码、执行和异常处理。

## 本地检查

格式检查使用 clang-format 14，许可检查使用 REUSE，冒烟程序使用 RISC-V
汇编器和链接器。以下以 Ubuntu 和 README 中已激活的虚拟环境为例：

```sh
sudo apt-get install clang-format-14 binutils-riscv64-linux-gnu
python3 -m pip install reuse==6.3.0
just format-check
just license-check
just smoke
./build/default/rviss --help
```

- `just format-check` 复用 CI 的[格式检查](.github/format.py)，对比 HEAD 和工作区，
  检查 Git 报告的空白错误，以及 `src/`、`include/` 下 C 源码和头文件的改动行。
  未忽略的新 C 文件整份检查。
- `just format` 只修复对应的 C 格式。提交前用 `git diff` 审阅结果。
  检查整个分支时，两条命令都可指定基准，例如 `just format-check origin/main`。
- [格式配置](.clang-format) 使用两空格缩进、80 列和 `CpuState* hart` 的指针写法。
  保留头文件顺序，指令和 CSR 的 `.def` 清单按列手工对齐。第三方源码不参加自动排版。

## 版权与许可

`just license-check` 运行 `reuse lint` 检查仓库文件的版权和许可声明。
安装 Just 和 REUSE 后即可单独运行，无需执行 `just setup`。

新增团队源码时，沿用 [src/main.c](src/main.c) 的 SPDX 文件头，按实际情况填写
年份和版权人。脚本的文件头放在 `#!` 行之后。已有版权及许可声明必须保留。
文档、指令和 CSR 清单、板卡 JSON 及部分配置文件由 [REUSE.toml](REUSE.toml)
统一标注。若引入新的许可证，在 [LICENSES/](LICENSES/) 中提供相应的完整文本。

## 验证改动

一次改动围绕一个可观察的行为。修复异常时，除了检查原因和故障地址，
还应验证不该写回的寄存器是否保持原值。优先用实际指令和已知结果构造用例。

[CI](.github/workflows/ci.yml) 检查格式和项目许可，并在默认和扩展配置下
编译 RVISS、运行[冒烟程序](.github/smoke.S) 和检查命令行启动。复现扩展组：

```sh
BUILD_DIR=build/extended just configure -Dconfig=.github/extended.config
BUILD_DIR=build/extended just smoke
./build/extended/rviss --help
```

`just smoke` 复用 CI 的[运行脚本](.github/smoke.sh)，在默认板上执行最多 64 步。
程序检查压缩指令、浮点运算的规范 NaN 和无效操作标志，启用 Zba 时还检查
`sh1add`。只有模拟器正常退出
且串口恰好输出 `OK` 才通过。失败时查看构建目录中的 `smoke.log` 和
`smoke.uart`。这项检查不覆盖 Linux 启动或完整指令集。

## 代码边界

- [main](src/main.c) 解析命令行、调度 [Host](src/host/host.c) 的初始化、运行和清理，
  并决定进程退出码。初始化失败时也要调用 `host_shutdown()` 释放已分配的资源。
  [运行循环](src/host/run.c) 每一步先推进设备，再注入终端输入，
  最后采样板级信号、推进 hart。`host_run_steps` 返回的 [RunResult](include/machine/run.h)
  包含停止原因和本次增量；`machine_stats()` 返回本次初始化以来的累计值。
  调试读取只能用 `peek`。
- [Machine](src/machine/machine.c) 管理 hart、设备实例、映射、时钟参数和中断接线。
  现阶段只调度 hart 0。调试器通过 `machine_hart(0)` 读取状态。
  每步（包括 WFI 等待）推进一个逻辑 tick。只有注册了 `BoardPart.tick` 的设备实例
  按板卡清单顺序更新。CLINT 每 128 步递增 `mtime`，UART 根据自身配置换算接收超时。
  部件的 `init` 复位板卡提供的存储，返回 MMIO 接口。普通外设需要中断时提供
  `irq_level(index)`，板卡初始化时绑定 PLIC 源。运行时不按名字查找中断源。
  设备可调用 `machine_request_halt()` 请求关机。触发请求的写指令先执行完，
  即使用完最后一个 tick 也返回 `RUN_HALTED`，直到再次 `machine_init`。
  新设备的客户机描述在 [DTS 导出](src/host/dts.c) 中维护。
  [物理地址空间](src/memory/paddr.c) 只解析区域并传输字节。
- [RV64](src/target/riscv64/step.c) 负责取指、译码、执行、访存权限和陷阱。
  [StepResult](include/cpu/step.h) 只区分退休、同步异常、WFI 等待和唤醒后直接进入中断。
  退休或同步异常后若接收中断，返回值仍表示该指令的结果。当前 PC 和陷阱 CSR 从 hart 读取。

[源码清单](src/meson.build) 将 RV64、内存和公共代码编入内部静态库 `rviss_core`。
Host、板卡、外设、cJSON 和 Zstd 只链接到命令行程序。板卡部件通过构造函数注册，
需直接链接到可执行文件。

## 修改构建规则

- 本地开发和 CI 共用 [env/](env/) 中的系统包与工具版本清单。
  第三方源码版本在 [deps/west.yml](deps/west.yml) 中固定到完整提交哈希。
  用 `just deps build` 同步和构建，保持 `install/repo/` 中的源码干净。
  新增或升级依赖时核对上游声明，分发二进制时随包附上所需的版权和许可文本。
- 在 [deps/deps-build.just](deps/deps-build.just) 调用上游构建系统，
  将头文件和静态库安装到 `install/include/` 和 `install/lib/`。
  [Meson](meson.build) 只检查和引用安装产物，不读取 West 清单或依赖构建脚本。
  CI 在每个编译或功能检查任务中先执行一次 `just deps build`，再配置 RVISS。
  cJSON 使用 CMake；SoftFloat 使用 x86-64 宿主的 Makefile，需显式传入 `SPECIALIZE_TYPE=RISCV`，
  否则上游默认的 `8086-SSE` 会影响 NaN 等浮点结果。
- 新增源码时，在所属目录的 `meson.build` 登记。可选源码用
  `riscv.add(when: 'CONFIG_…', if_true: files(…))`，可参考 [指令清单](src/target/riscv64/instr/meson.build)。
- 在 [Kconfig](Kconfig) 或相应子系统的 Kconfig 中定义选项。
  [Meson](meson.build) 调用 Kconfiglib 的 `genconfig`，再用 `keyval.load()`
  读取构建目录的 `.config`。C 代码使用 `CONFIG_FOO` 前包含 `<autoconf.h>`。
  布尔选项开启时宏的值为 `1`，关闭时不定义。配置头内容变化时，Ninja 会重编
  所有直接或间接包含它的源文件。
- [Justfile](Justfile) 提供常用入口。`BUILD_DIR` 默认是 `build/default`。
  `just compiledb` 将根目录编译数据库链接到所选构建目录。
  依赖清单或构建规则变更后，显式运行 `just deps build` 刷新安装产物。

## 提交与评审

每个提交保留一个能独立构建和验证的变化，把批量格式化与行为修改分开。
标题用 `类型(范围): 动作和对象`，范围可以省略。例如：

```text
fix(mmu): check permissions on the second page of a load
test(riscv): cover compressed loads at a page boundary
docs: explain the default board memory map
```

PR 说明触发条件、修改前后的行为、实际执行的检查与尚未覆盖的情况。
