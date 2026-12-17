# RVISS Agent 工作约定

## 目标与上下文

RVISS 是 RV64 功能模型。当前目标为 RV64GC + M/S/U + Sv39，并能稳定启动 Linux。
difftest、Spike bridge 和 checkpoint 已按用户要求从源码删除，不要加回，除非用户重新要求。
当前阶段以单 hart 为默认；H 和其它扩展后续加入。不做多 ISA/RV32 抽象或周期模型。

- 本次任务的目标、授权和范围由用户请求决定。
- 开始实现前，检查相关源码、测试、配置和调用方；不要把 README 的完成声明当作已验证事实。
- 项目不维护独立的测试和文档目录。使用外部程序验证，开发说明集中在
  [README](README.md) 和 [贡献指南](CONTRIBUTING.md)。
- Linux 输入已固定为 `/home/yang/study_dir/riscv_embedded` 的本地源码，
  使用 RV64GC、单 hart、Sv39、OpenSBI FW_PAYLOAD 内含 Linux Image、
  内核内置静态 BusyBox initramfs。构建和运行脚本在 `tools/linux/`，
  工件在 `build/linux/artifacts/`。
  QEMU 工件验收和 RVISS 自身验收必须分别记录。
- 遵循现有源码布局和格式约定；涉及语义按固定版本的规范判断。
- 规范是语义依据；Spike 是独立差分参考；NEMU/QEMU 是实现参考。
  外部仓库内的 agent 规则不支配 RVISS。

## 实现边界

- 保持 C 核心、West + Just + Kconfiglib + Meson + Ninja、解释器和 RV64 单目标。
- 扩展语义放在 `src/target/riscv64`；引擎通过明确的执行/结果接口与它交互。
  不为假设中的 JIT、插件或其它 ISA 建立框架。
- 设备不读取 CPU 私有 CSR；板级负责设备映射和 IRQ 接线。
  RISC-V 地址翻译、有效特权和 PMP 检查集中在访问路径。
- 指令编码/扩展元信息集中维护；CSR 清单管理元信息，
  有 WARL、别名或副作用的 CSR 使用显式访问处理。
- 分清正常退休、同步异常、异步中断、暂停与宿主错误。
  故障不能写入目的寄存器或伪装为退休；规范允许的隐式内存副作用另行处理。
- 文本 trace 只观察。checkpoint 不在当前源码里。
- 同一输入可重放。逻辑时间、累计退休数、客户机计数器和事件序号分别管理。
- 未完成能力不得宣称已支持；导出符号、空函数、编译通过均不等于 ABI 可用。

## 工作闭环

1. 小任务给出简短范围说明后执行；跨模块任务在对话中说明任务契约和检查点。
2. 澄清会改变用户目标或外部行为的关键歧义；常规内部实现选择记录假设后继续。
3. 每次交付一个可验证行为。普通指令按语义组拆分，复杂 MMU/CSR/设备按规则拆分。
4. 使用边界用例、真实执行路径和独立参考；不要复制实现公式作为测试 oracle。
5. 运行与改动相关的验证，失败时保留首个差异和最小复现。
   不得改期望、扩大 skip 或关闭检查来取得通过。
6. 基线失败与本次回归分开报告。需要扩大范围时解释依赖，不顺手重构。
7. 更新相关任务状态与证据；仅提炼可复用结论，不保存整段聊天作为每次必读上下文。
8. 固定 Linux 启动仍然是已完成能力。difftest 与 checkpoint 已删除，
   不要把旧总契约里的对拍或快照当成当前任务。用户要求提交时再创建 Git 提交，
   写清验证与未完成项；origin 为 git@github.com:yangyue2001/RVISS.git。

## 自主执行与报告

在已授权范围内，读代码、修改文件、运行本地测试、修复并重测无需逐步确认。
对拍 ABI 和架构接口改动若属于已授权任务，检查调用方和更新契约后继续。
对无授权的破坏性操作、对外发布，以及必须由用户裁决的产品目标变更再询问。
工具沙箱权限以运行环境为准。

完成时报告行为变化、相关文件、实际运行的命令与结果、未验证项和任务记录。
命令未运行、依赖缺失、测试跳过或超时必须明示，不能写为“已验证”。

## 本工作区构建提示

按 README 使用 `env/` 中的清单准备开发工具。使用项目虚拟环境时执行 `. env/.venv/bin/activate`。
首次构建运行 `just setup` 准备依赖和默认配置，再运行 `just compile`。已有依赖时，
新建构建目录只需先执行 `just configure`。日常编译用 `just compile`。
第三方版本固定在 `deps/west.yml`，构建规则在 `deps/deps-build.just`。
修改清单或构建规则后显式运行 `just deps build`，配置和编译不会自动刷新依赖。
不要直接修改 `install/repo/` 下的依赖。各配置共享 `install/include/` 和 `install/lib/`。
用 `./build/default/rviss --help` 检查命令行启动。
用 `just menuconfig` 调整功能，扩展组用
`BUILD_DIR=build/extended just configure -Dconfig=.github/extended.config`，
再用 `BUILD_DIR=build/extended just compile` 编译。每个目录独立配置。
必要时在首次 setup 前指定 `CC=/usr/bin/gcc` 绕开 ccache。不要删除 build/ 下的固定 Linux 工件。
