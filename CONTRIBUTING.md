# 参与 RVISS 开发

[报告问题](#报告问题或提出建议) · [提交修改](#提交与评审) · [本地检查](#本地检查) ·
[复现 CI](#在本地复现-ci) · [代码边界](#代码边界) · [添加扩展](#添加-risc-v-扩展) ·
[添加 CSR](#添加-csr) · [修改构建规则](#修改构建规则)

## 报告问题或提出建议

先搜索[已有 Issue](https://github.com/yangyue2001/RVISS/issues)，有相同问题时可以补充复现信息。
如果还没有相关讨论，请[新建 Issue](https://github.com/yangyue2001/RVISS/issues/new/choose)：

- **错误报告**：提供 `git rev-parse --short HEAD` 的结果、宿主环境、构建配置和复现命令。
  运行结果不符时，请附上板卡、最小可分享的程序、预期结果和第一处差异。
  例如，对拍失败时给出步号、PC 和第一个不一致的寄存器或访存操作。
- **功能建议**：说明想运行的程序或开发场景、当前限制和期望结果。
  涉及 ISA 行为时，注明扩展、规范版本和章节，便于确认预期。

## 提交与评审

1. Fork 仓库并克隆自己的副本，将原仓库设为 `upstream`。从最新的 `upstream/main`
   创建主题分支。已配置过 `upstream` 时跳过第一条命令。

   ```sh
   git remote add upstream https://github.com/yangyue2001/RVISS.git
   git fetch upstream
   git switch --no-track -c fix/my-change upstream/main
   ```

2. 按 [README](README.md#quick-start) 准备环境并确认基线。修改后运行[本地检查](#本地检查)，
   根据改动范围[验证行为](#验证改动)。只改文档时，检查链接并实际运行改过的示例。
3. 用 `git diff --cached` 核对暂存内容后提交。提交后用 [gitlint](.gitlint) 检查分支上的
   提交信息，再检查整个分支的格式。直接克隆原仓库的开发者可将 `upstream/main` 换为 `origin/main`。

   ```sh
   just commit-check upstream/main..HEAD
   just format-check upstream/main
   ```

4. 用 `git push -u origin HEAD` 推送主题分支，向原仓库的 `main` 发起 PR。
   [PR 模板](.github/pull_request_template.md)中写明触发条件、修改前后的行为、实际执行的检查与未覆盖的情况。

### 提交信息

每个提交保留一个能独立构建和验证的变化，把批量格式化与行为修改分开。
标题用 `类型(范围): 动作和对象`，最多 80 个字符，范围和正文都可以省略。
类型可以是 `build`、`chore`、`ci`、`docs`、`feat`、`fix`、`perf`、`refactor`、
`revert`、`style` 或 `test`。例如：

```text
fix(mmu): check permissions on the second page of a load
test(riscv): cover compressed loads at a page boundary
docs: explain the default board memory map
```

`just commit-check` 不带参数时只检查最近一次提交。它不检查还没提交的改动。

## 本地检查

在仓库根目录执行。以下检查不需要构建第三方库：

```sh
. env/.venv/bin/activate
just cjk-check
just format-check
just license-check
```

- `just cjk-check` [全量扫描](.github/actions/source-checks/no-cjk.py) Git 跟踪的文本和未忽略的新文本。
  源码注释、字符串、脚本和 Kconfig 请使用英文。汉字、假名、韩文音节、CJK 标点和全角字符等
  会触发检查，输出文件名和行号。`*.md`、`*.rst`、根目录的 `LICENSE` 和 `LICENSES/` 除外。
- `just format-check` 复用 CI 的[格式检查](.github/format.py)，对比 HEAD 和工作区，
  检查 Git 报告的空白错误，以及 `src/`、`include/` 下 C/C++ 源码和头文件的改动行。
  尚未跟踪且未被忽略的上述文件会整份检查。
- `just format` 只修复对应的 C/C++ 格式。提交前用 `git diff` 审阅结果。
  检查整个分支时，两条命令都可指定基准，例如 `just format-check upstream/main`。
- [格式配置](.clang-format) 基于 LLVM，使用两空格缩进、80 列和 `CpuState *hart` 的指针写法。
  `clang-format-14` 在同一组内排序头文件；有顺序依赖的头文件用空行分组。
  `.def` 清单按列手工对齐，第三方源码不参加自动排版。

## 版权与许可

`just license-check` 运行 `reuse lint` 检查仓库文件的版权和许可声明。
安装 Just 和 REUSE 后即可单独运行，无需执行 `just setup`。

新增团队源码时，沿用 [src/main.c](src/main.c) 的 SPDX 文件头，按实际情况填写
年份和版权人。脚本的文件头放在 `#!` 行之后。已有版权及许可声明必须保留。
文档、指令和 CSR 清单、板卡 JSON 及部分配置文件由 [REUSE.toml](REUSE.toml)
统一标注。若引入新的许可证，在 [LICENSES/](LICENSES/) 中提供相应的完整文本。

## 验证改动

日常修改后先运行 `just smoke`，它会增量编译当前构建目录并运行[示例程序](.github/smoke.S)。
涉及指令、CSR 或访存时，再用能触发改动的最小程序检查结果。例如，修复异常时，
除了核对原因和故障地址，还应确认不该写回的目的寄存器保持原值。

### 在本地复现 CI

首次按 [README](README.md#quick-start) 执行 `just setup`。下列命令与工作流共用
[同一份脚本](.github/ci.sh)，复用 `install/` 中的依赖，将产物放在
`build/ci/<编译器>-<配置>/`，与日常开发的 `build/default/` 分开。

| 要复现的任务 | 命令 |
| --- | --- |
| [Checks](.github/workflows/ci.yml) 的 GCC 或 Clang 编译任务 | `just ci-build gcc` 或 `just ci-build clang` |
| 只检查一个编译配置，例如 GCC + Sv48 | `just ci-build gcc sv48` |
| [Functional](.github/workflows/functional.yml) 的默认配置 | `just ci-smoke` |
| 单独复现某个功能任务 | `just ci-smoke extended`、`just ci-smoke sv48` 或 `just ci-smoke rvb23` |

- `ci-build` 默认检查 `default`、[extended](.github/extended.config)、[sv48](.github/sv48.config)
  和 [rvb23](.github/rvb23.config) 四种配置，核对生成的 `.config`，再编译模拟器。
  Checks 中的源码检查独立运行，见[本地检查](#本地检查)和[提交信息](#提交信息)。
- `ci-smoke` 每次选择一种配置，检查配置、运行 `just smoke` 并验证 `rviss --help`。
  `default` 和 `sv48` 使用 GCC；`extended` 和 `rvb23` 使用 Clang。
  这两个 Clang 配置在编译和功能任务中都开启 ASan 和 UBSan。

失败时先查看对应构建目录下的 `.config`、运行日志 `smoke.log` 和串口输出 `smoke.uart`。
例如 `just ci-smoke extended` 的日志在 `build/ci/clang-extended/smoke.log`。
工作流不构建 Spike 适配器。涉及对拍时，另外运行 [Spike 示例](README.md#differential-testing-with-spike)。

### 冒烟检查的范围

`just smoke` 复用 CI 的[运行脚本](.github/smoke.sh)，在默认板上执行最多 320 步。
程序检查压缩指令、浮点运算的规范 NaN 和无效操作标志，以及 `misa.B`、
`satp` 和 `menvcfg` 的读回值。启用 Zba 或 Zicntr 时分别执行 `sh1add` 或
`rdcycle`。对只读的 `mhartid`，检查零立即数只读、值为零的非零源寄存器仍请求写入，
并确认非法写入不会修改目的寄存器。还会验证非对齐写 UART 的异常原因、地址和寄存器原值，
并在允许非对齐读写时验证 RAM 访问。RVB23 还覆盖条件置零、MOP、WRS、缓存块、
性能计数器溢出、定时器、Svnapot 与 Svpbmt 组合映射及委托后的 `stval`。
访存检查包括 NC 和 IO 的 AMO 限制、IO 非对齐读异常，以及跨入 IO 页时写入不会部分生效。
LR/SC 检查在 LR 后写入另一个地址，再通过同一物理地址的虚拟别名执行 SC，
确认首次 SC 写入成功，第二次 SC 失败且未改写内存。
只有模拟器正常退出且串口恰好输出 `OK` 才通过。
这项检查不覆盖 Linux 启动或完整指令集。

## 代码边界

修改指令或访存前，可以从[单步执行入口](src/target/riscv64/step.c)追踪译码、执行和异常处理。

- [main](src/main.c) 解析命令行、调度 [Host](src/host/host.c) 的初始化、运行和清理，
  并决定进程退出码。初始化失败时也要调用 `host_shutdown()` 释放已分配的资源。
  [Monitor](src/host/monitor.c) 选择批处理或交互调试，两种模式都由 `monitor_execute()`
  请求执行并报告停止原因。[运行循环](src/host/run.c) 每一步先推进设备，再注入终端输入，
  最后采样板级信号、推进 hart。`host_run_steps()` 返回的 [RunResult](include/host/run.h)
  包含停止原因和本次增量；`machine_stats()` 返回本次初始化以来的[累计统计](include/machine/stats.h)。
  调试读取只能用 `peek`。
- [Machine](src/machine/machine.c) 管理 hart、RAM、设备实例、映射、时钟参数和中断接线。
  Host 使用 [Machine 接口](include/machine/machine.h) 和[板卡配置](include/machine/board.h)。
  设备注册、实例查找和中断接线保留在 [Machine 内部](src/machine/internal.h)。
  现阶段只调度 hart 0。调试器通过 `machine_hart(0)` 读取状态。
  `board_parts[]` 列出编入的设备类型。按 JSON 顺序调用 `init(node, index)` 创建实例，
  同类设备的序号只在初始化时使用。MMIO、`tick(ctx)` 和 `irq_level(ctx)` 共用实例指针。
  每步（包括 WFI 等待）按清单顺序调用有 `tick` 的设备。CLINT 每步递增 `mtime`，
  UART 将接收超时换算为同一时钟的 tick 数。PLIC 不单独计时。
  终端输入注入后，`machine_step_hart()` 通过[中断接线](src/machine/irq.c)
  采样一次外设请求，将时间和中断电平一起交给 hart 后执行。
  读 Claim 时重新仲裁并清除选中请求的 pending 位；写有效的 Complete 后，
  若外设仍保持高电平，下一次采样可再次挂起该源。
  设备可调用 `machine_request_halt()` 请求关机。触发请求的写指令先执行完，
  即使用完最后一个 tick 也返回 `RUN_HALTED`，直到再次 `machine_init`。
  新设备的客户机描述在 [DTS 导出](src/host/dts.c) 中维护。
- [RAM](src/memory/ram.c) 只负责分配、释放和按偏移读写，不保存客户机物理基址。
  Machine 把 RAM 映射为 `PMA_MEMORY`，把外设寄存器映射为 `PMA_MMIO`，释放前先解除映射。
  [镜像装载器](src/host/image.c) 通过 `machine_ram_ptr(addr, len)` 校验整段地址属于板上 RAM。
  [物理地址空间](src/memory/paddr.c) 只解析区域并传输字节。
  [取指](src/target/riscv64/fetch.c) 和译码共用 `riscv_is_compressed()` 判断指令长度，
  压缩指令只保留低 16 位。取指与普通数据访问共用[地址准备](src/target/riscv64/mmu/prepare.h)。同一页内、
  PBMT 无覆盖且 4 字节均通过 PMP 和物理区域检查时，可从普通 RAM 一次读取 4 字节。
  无法合并时（包括带读观察回调的映射），先取低半字，只有需要时才取高半字。
  两个半字分别检查 PMP 和物理区域；同页复用翻译，跨页重新翻译。
  高半字故障时以 `pc + 2` 报告故障地址。
  只包装写回调时保留 RAM 直读；替换上下文时两个方向都回退到回调。
  普通数据读写通过 `riscv_load()` 和 `riscv_store()` 进入私有的 `riscv_vaddr_access()`。
  它负责按长度和对齐策略组织传输，与取指共用地址翻译和权限检查。
  开启 `CONFIG_RV_SOFT_TLB` 时，取指、普通对齐读写共用 [HostTLB](src/target/riscv64/mmu/host_tlb.h) 的实现，
  分表缓存各自已获准访问的 RAM 页。命中后通过页指针和页内偏移访问当前数据。
  未命中时先按实际访问范围检查；只有默认内存属性、整页通过 PMP/PMA 且对应方向可直访时才缓存。
  整页检查失败只影响填表。外部驱动在运行中改变映射或回调后，须在恢复执行前对每个受影响的 hart
  调用 `cpu_rebuild_runtime()`。
  只有分页时跨 4 KiB 边界的非对齐读写才分成两段，两段检查均通过后才传输数据。
  两段都按原指令的非对齐属性检查，即使某一段本身对齐。
- [RV64](src/target/riscv64/step.c) 负责取指、译码、执行、访存权限和陷阱。
  取指和指令执行用 [TrapResult](src/target/riscv64/local_include/trap.h) 报告同步异常。
  `riscv_step()` 在取指前仲裁中断，只有正常退休才提交指令的下一条 PC 和计数器增量。
  开启 `CONFIG_RV_INSN_CACHE` 时，在仲裁和 WFI 检查之后按虚拟 PC、特权级和当前代数查找。
  只有同页普通 RAM 直读且译码成功才填入。命中时复用取指权限检查结果，仍按当前状态
  读取寄存器、检查指令自身的特权要求并采样计数器使能。
  [缓存失效](src/target/riscv64/local_include/cache.h) 分两类：`FENCE.I` 只清本 hart 的指令缓存；
  翻译或取指权限失效时统一调用 `riscv_flush_translations()`，同时清除 TLB 和指令缓存。
  [StepResult.event](include/cpu/step.h) 区分退休、同步异常、WFI 等待和中断入口。
  WFI 根据 `mie & mip` 唤醒；能否进入中断还取决于当前特权级、全局使能和委托。
  每次 `riscv_step()` 只返回一个结果。xRET、CSR 写入或计数器溢出后，
  下一步在取指前用更新后的 hart 状态和新采样的输入仲裁中断。
  若进入中断，该步返回 `STEP_INTERRUPT`，不取指、不增加退休数。Host 不在退休后再次仲裁。
- [Zicsr](src/target/riscv64/instr/zicsr/exec.c) 根据指令编码决定读写意图，调用
  [csr_access](src/target/riscv64/local_include/csr.h)，成功后才写回目的寄存器。
  权限检查、别名和读改写行为由 [CSR 模块](src/target/riscv64/csr/csr.c) 处理。
  [计数器](src/target/riscv64/csr/counters.h) 在执行前采样使能，退休时跳过本条指令显式写入的计数器。

[源码清单](src/meson.build) 将 RV64、内存和公共代码编入静态库 `rviss_core`。
Host、板卡和外设不进入核心库。使用 [独立构建](README.md#embed-the-core-in-another-program)
时，库和安装的 `autoconf.h` 必须来自同一次构建。新增设备类型时，
在 [设备清单](src/device/meson.build) 和 `board_parts[]` 中使用同一个 Kconfig 开关。

[对拍](src/host/difftest/difftest.c) 是可选的 Host 功能。`host_init()` 装载镜像后创建参考端并比较复位状态。
批处理和调试器共用 `host_run_steps()`。只有运行循环调用 `machine_step_hart()`；
每个 tick 只采样一次 [HartInputs](include/cpu/inputs.h)。每个事件后，
`difftest_check()` 用同一份输入推进参考端并比较状态。
首次执行差异返回 `RUN_MISMATCH`，调试器保留现场并停止执行。
正常结束时 `host_run()` 只打印对拍统计，`host_shutdown()` 在释放板卡之前销毁参考端。
[DUT](src/host/difftest/dut.c) 从已初始化的板卡和 CPU 能力提取参考端配置。
仅开启对拍时，装载器才记录需要复制的 RAM 区间。`create()` 使用最终装载的字节初始化
独立的零填充 RAM，返回后 Host 释放区间表。镜像范围不参与逐步比较。
[状态比较](src/host/difftest/compare.c) 直接读取当前 hart，寄存器组不一致时再逐项报告。
[参考端接口](src/host/difftest/ref.h) 将只读操作表 `RefOps` 和 `create()` 返回的实例分开。
`--diff=spike` 选择 [Spike 适配器](src/host/difftest/ref/spike/spike.cc) 的 `spike_ops`。
适配器只在首次采样或值改变时更新对应的时间或外部中断线，不覆盖软件中断位。
[RAM 写入检查](src/host/difftest/store.c) 在装载镜像后包装 RAM 写回调。
Spike 通过 `memtracer_t` 独立报告写入。双方只记录当前事件的物理地址、长度和数据指针，
待参考端执行完毕再比较写入的字节，因为 Spike 在清零缓存块之前就会报告 `CBO.ZERO`。
一条跨页指令最多产生两段写入；只有跨页且物理地址连续的两段才能与一次连续写入匹配。
发生异常时也检查已完成的写入，不能用异常结果跳过比较。
[MMIO 回放](src/host/difftest/mmio.c) 在执行前包装设备映射的读写回调，
每个事件结束时检查请求是否一一匹配。调试器的 `peek` 直达原设备，不参与回放。
两边的 SoftFloat 版本和异常标志存储方式不同，链接时 RVISS 的私有静态库
应先于 Spike 的共享库。对拍期间不得把 DUT 的执行结果回写给参考端。

## 添加 RISC-V 扩展

每项能力只定义一次。按主要职责选择配置入口，而非按所有使用它的模块分别设开关：

- [instr/Kconfig](src/target/riscv64/instr/Kconfig)：非特权指令和组合依赖。
  `RV_B` 是快捷选择；`RV_HAS_B` 由 Zba、Zbb、Zbs 推导，供 `misa.B` 使用。
- [csr/Kconfig](src/target/riscv64/csr/Kconfig)：以 CSR 为主的扩展，包括只涉及
  特权 CSR 的能力。Zicntr 是非特权扩展，仍影响 `mcounteren` 和 `scounteren`。
- [目标 Kconfig](src/target/riscv64/Kconfig)：RVB23 预设、指令和 CSR 共享的开关、
  Svinval 等特权能力。预设只选择扩展，执行路径不判断预设名称。
- [mmu/Kconfig](src/target/riscv64/mmu/Kconfig)：可选分页扩展、PMP 和非对齐策略。
  Bare 和 Sv39 固定支持，Sv48 可选。`satp` 写入和页表遍历共用
  [模式判定](src/target/riscv64/local_include/mmu.h)。

各模块共享构建目录的 `autoconf.h`。Host 在导出设备树和初始化对拍时通过
[`cpu_features()`](src/target/riscv64/features.c) 查询构建支持的 ISA 和最高分页模式。
需要公布的扩展在 [extensions.def](src/target/riscv64/extensions.def) 中用对应的
`CONFIG_RV_*` 宏控制，按基础 ISA、单字母、多字母的顺序排列。B 公布为 Zba、Zbb、Zbs，
Sv48 由 `mmu-type` 表示。平台预设放在根 [Kconfig](Kconfig)。

例如 `RV_ZICBOZ` 同时启用 [CBO 译码](src/target/riscv64/instr/cbo/cbo.def)
和 [envcfg 的 CBZE 位](src/target/riscv64/csr/priv-m/masks.h)。
CSR 层处理字段的读写约束。[CBO 执行层](src/target/riscv64/instr/cbo/exec.c)
检查指令权限、计算块首地址、转换异常，并在检查通过后执行清零。
CBO、LR/SC、AMO 和 AMOCAS 调用
[`riscv_access_prepare()`](src/target/riscv64/local_include/access.h) 按 `DataAccess` 准备一个自然对齐的数据目标。
执行层不能自行组合访存方向和策略；取指不走该接口。
该接口复用 `mmu_prepare_span()`，AMO 和 AMOCAS 只匹配一次目标 PMP 条目，同时要求读写权限。
接口返回 `TrapResult`，成功时才填入仅供本条指令使用的 `MemTarget`。
页表遍历可以读取 PTE，准备阶段不读写目标数据。
`RV_HAS_CBO` 只控制共享指令实现的编译。`senvcfg` 固定存在，字段由各自的扩展控制。
正常执行通过 `csr_access` 写入 PMP 和 Zihpm 选择器。PMP 存储值变化时重建区间表并刷新
TLB 和指令缓存；选择器写入时按实际存储值更新各特权级的计数掩码。以上派生状态都属于 `hart->runtime`。
外部驱动直接替换已初始化 hart 的 `arch`，或在执行期间直接更改代码、页表或物理映射后，
在继续执行前调用 `cpu_rebuild_runtime()`。

### 添加 CSR

基线的机器态和监管态寄存器分别归入 `csr/priv-m/` 和 `csr/priv-s/`。
扩展新增的寄存器归入 `csr/<扩展名>/`。例如 `stimecmp` 虽然是 S 态寄存器，
其定义和访问条件都在 [sstc/](src/target/riscv64/csr/sstc/)。
扩展仅增加字段时，位编码放在原寄存器的 `encoding.h`，由对应的 `masks.h` 组合掩码。
例如 [M 态掩码](src/target/riscv64/csr/priv-m/masks.h) 控制 `menvcfg.STCE`，
[S 态掩码](src/target/riscv64/csr/priv-s/masks.h) 复用 `mstatus` 的共享字段。

在所属目录的 `.def` 中同时写编号和访问规则。例如：

```c
CSR_RW(mscratch, 0x340)
CSR_MASKED(medeleg, 0x302, MEDELEG_MASK)
CSR_REG(stimecmp, 0x14D, ~0ull, ~0ull, .check = csr_check_stimecmp)
CSR_CUSTOM(time, 0xC01, csr_read_time, .check = csr_check_counter)
```

[all.def](src/target/riscv64/csr/all.def) 由两处展开：[addr.h](src/target/riscv64/csr/addr.h)
生成清单中的全部编号常量，[table.c](src/target/riscv64/csr/table.c) 在编译期检查所有扩展
的编号是否重复，只注册当前配置支持的访问行为。
M/S 共享的 WARL 规则放在 [priv.c](src/target/riscv64/csr/priv.c)。
Machine 调用 `cpu_reset(hart, hart_id, reset_pc)`。CPU 清零 hart 后，由 `csr_init` 设置
`mhartid` 和 `mstatus` 的复位值。

- 只有独立存储才在 [CsrState](include/cpu/csr_state.h) 中声明字段。全位可读写用
  `CSR_RW`，读写掩码相同用 `CSR_MASKED`，掩码不同或需要回调时用 `CSR_REG`。
  共享字段用 `CSR_ALIAS`，如 `sstatus` 复用 `mstatus`。这些宏绑定的字段必须是
  `word_t` 或其别名 `reg_t`，编译时检查类型。按需指定 `.check`、`.read` 和 `.write`。
  [`csr_storage()`](src/target/riscv64/csr/internal.h) 返回底层存储地址，别名可以共享同一地址。
  读回调返回指令可见的值，例如 `mstatus` 和 `sstatus` 在读取时根据 FS、VS、XS 计算 SD。
  写回调负责字段约束和副作用。自定义回调替代对应的默认操作，需自行处理掩码或复用 `csr_default_write`。
- 完全由回调处理的寄存器用 `CSR_CUSTOM`，第三个参数必须是读取函数名。
  例如 `time` 来自 hart 输入，`frm` 的回调负责提取和更新 `fcsr` 中的字段。
  写入通过权限检查后，若没有指定 `.write`，则忽略写入。
- CSRRS、CSRRC 及其立即数形式默认对读取值置位或清位。只有 `mip` 设置了
  `.rmw_from_storage = true`，以软件存储值为基础修改，避免把外部中断信号写回。
  返回给 rd 的 SEIP 仍是软件位与 PLIC 输入的逻辑或。
- 在 `all.def` 里用 `#if defined(CSR_ADDR_ONLY) || defined(CONFIG_RV_XXX)`
  包含可选扩展清单。需要回调时，在
  [table.c](src/target/riscv64/csr/table.c) 引入声明，在
  [csr/meson.build](src/target/riscv64/csr/meson.build) 里用同一开关选择实现文件。
  例如 Zicntr 的 `cycle`、`instret` 复用机器计数器。关闭 Zicntr 时，机器计数器仍可用。
- 仅扩展独占的状态按组编译。例如 `CONFIG_RV_PMP` 控制整个 `PmpState pmp`
  成员和对应的 CSR 回调。关闭时保留读零、写忽略的注册项。由于 `CpuState`
  布局随配置变化，使用该类型的代码须与核心库使用同一份 `autoconf.h`。
- 未注册的编号触发非法指令。仅在明确需要读零、忽略写入的占位行为时使用
  `CSR_RAZ_WI`，仍会检查特权级和只读编码。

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

[通用源码检查](.github/actions/source-checks/action.yml) 可以由其他仓库单独调用。
调用方先用 `fetch-depth: 0` 检出完整历史，提供 `python3`、`gitlint` 和 `reuse` 命令。
检查使用调用仓库的 `.gitlint` 和 REUSE 声明，输出 `base` 供该仓库的增量格式检查使用。
