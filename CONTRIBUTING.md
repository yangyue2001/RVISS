# 参与 RVISS 开发

先按 [README](README.md) 构建并跑通回归。修改指令或访存前，可以沿着
[C.LW 的执行路径](docs/architecture.md) 找到相应的编码、执行函数和异常边界。

## 本地检查

在基本构建依赖之外，格式检查需要 Git、Python 3 和 clang-format 14。
以下命令在仓库根目录执行：

```sh
sudo apt-get install git python3 clang-format-14
make format-check
make -j4 check
```

- `make format-check` 对比 HEAD 和工作区，检查 Git 报告的空白错误以及
  `src/`、`include/`、`tests/` 中的 C 源码和头文件。未忽略的新 C 文件整份检查。
- `make format` 只修复对应的 C 格式。提交前用 `git diff` 审阅结果。
  检查整个分支时，两条命令都可附加 `BASE=origin/main`。
- [格式配置](.clang-format) 使用两空格缩进、80 列和 `CpuState* hart` 的指针写法。
  保留头文件顺序，指令和 CSR 的 `.def` 清单按列手工对齐。第三方源码不参加自动排版。

## 回归用例

一次改动围绕一个可观察的行为。修复异常时，除了检查原因和故障地址，
还应验证不该写回的寄存器是否保持原值。优先用实际指令和已知结果构造用例。

新增裸机用例可参考 [rvc_decode.S](tests/rvc_decode.S)。在成功和失败路径分别
进入 `pass` 和 `fail` 循环，把源码列入 [.gitignore](.gitignore) 的测试放行列表，
并在 [scripts/check.sh](scripts/check.sh) 登记文件名和步数。失败时检查
`build/tests/` 中的日志和 ELF。

[CI](.github/workflows/ci.yml) 会并行检查格式并运行两组回归。默认组使用
`make defconfig`。复现扩展组时，在另一份干净检出中执行：

```sh
KCONFIG_ALLCONFIG=.github/extended.config make defconfig
make -j4 check
```

两组使用同一批 RV64GC 测试。它们验证两种配置都能运行这些程序，不能代替
每个扩展的专项测试。单独指定 `BUILD_DIR` 仍会共享根目录的 `.config` 和生成的头文件。

## 提交与评审

每个提交保留一个能独立构建和验证的变化，把批量格式化与行为修改分开。
标题用 `类型(范围): 动作和对象`，范围可以省略。例如：

```text
fix(mmu): check permissions on the second page of a load
test(riscv): cover compressed loads at a page boundary
docs: explain the default board memory map
```

PR 说明触发条件、修改前后的行为、实际执行的检查与尚未覆盖的情况。
