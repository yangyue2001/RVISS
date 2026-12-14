# RVISS

RVISS 是用 C 编写的单 hart RV64 指令集模拟器。它以解释方式运行 RISC-V
程序，建模寄存器、异常、地址翻译和内存映射设备。可以用它观察一条压缩指令
如何执行，也可以让裸机程序通过 CLINT 触发中断，检查陷阱入口处的状态。

默认配置包含 RV64GC、M/S/U 特权级和 Bare 地址访问。Sv39、PMP、位操作及
部分 Z 扩展可通过 Kconfig 启用。RVISS 关注指令的架构效果，不模拟流水线时序。

## 第一次运行

在 Ubuntu 上安装构建工具和用于生成测试 ELF 的 RISC-V binutils：

```sh
sudo apt-get update
sudo apt-get install build-essential flex bison libzstd-dev binutils-riscv64-linux-gnu
make defconfig
make -j4 check
```

这会生成 `build/rviss`，并在默认板上运行四个裸机程序。看到四行 `PASS`
即表示回归通过。只构建模拟器可以用 `make -j4 app`，不需要交叉工具链。
已有本地配置时可跳过 `make defconfig`，它会重新生成默认配置。

例如，重跑压缩指令测试：

```sh
./build/rviss --steps 256 build/tests/rvc_decode.elf
riscv64-linux-gnu-nm build/tests/rvc_decode.elf | grep ' pass$'
```

比较最后一行日志中的 `pc` 与 `pass` 的地址。这个程序在成功和失败时都会
进入循环，单看模拟器退出码无法区分结果。`make check` 会自动核对步数和地址。

## 运行自己的程序

[默认板](src/machine/boards/minimal.json) 在 `0x80000000` 映射 256 MiB RAM，
复位 PC 从 RAM 起点开始。裸二进制从 RAM 基址装入。小端 RV64 ELF 按
`PT_LOAD` 的物理地址装入，ELF 入口不会覆盖板卡复位 PC。链接时应确保
所有加载段都在 RAM 内，启动代码位于复位地址。

```sh
./build/rviss --board src/machine/boards/minimal.json --steps 1000 program.elf
./build/rviss --help
```

用 `make menuconfig` 调整编译选项（需要 `libncurses-dev`），用 `--board`
选择运行时设备及地址。启用 Sv39 等平台选项不会生成 Linux 启动镜像。

## 阅读源码

- [一条指令的执行路径](docs/architecture.md)：从 `C.LW` 的半字取指到寄存器写回。
- [贡献指南](CONTRIBUTING.md)：代码风格、提交约定和 CI 的本地复现。
- [第三方组件](THIRD_PARTY.md)：依赖来源和各自的许可声明。
