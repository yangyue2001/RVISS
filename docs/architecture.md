# 从 C.LW 到寄存器写回

假设 `pc = 0x80000000`、`x9 = 0x80001000`，当前指令是
`c.lw x8, 4(x9)`。它和 `lw x8, 4(x9)` 都要读取地址 `0x80001004`
上的四个字节，符号扩展后写入 `x8`。两条指令的区别在编码和顺序 PC。

## 取指

[解释器](../src/engine/interpreter/interp.c) 每步先调用
`machine_advance()` 推进设备，再由 [machine_update()](../src/machine/machine.c)
采样中断线并进入 `riscv_step()`。设备通过板级接线提供中断电平，不需要读写 CPU 的 CSR。

[execute_one()](../src/target/riscv64/step.c) 从当前 PC 取第一个半字。
对本例的压缩指令，这两个字节已经足够；普通 32 位指令才继续取第二个半字。
因此，即便一条压缩指令正好位于页末，也不需要访问下一页。

## 译码

[译码器](../src/target/riscv64/decode.c) 启动时把指令模式编译为 key 和 mask，
按 opcode 或压缩象限与 funct3 建立候选表。运行时按清单顺序匹配候选项。
每个表项指定 `INSTR(name, pattern, decode, exec)`：

| 编码清单 | 操作数提取 | 结果类型 | 执行函数 |
| --- | --- | --- | --- |
| [C.LW](../src/target/riscv64/instr/c/zca/Zca.def) | [decode_CL_W](../src/target/riscv64/instr/c/operands.h) | `IOperands` | `exec_lw` |
| [LW](../src/target/riscv64/instr/i/i.def) | [decode_I](../src/target/riscv64/instr/operands.h) | `IOperands` | `exec_lw` |

本例两条路径都会得到 `{.rd = 8, .rs1 = 9, .imm = 4}`。
[formats.def](../src/target/riscv64/instr/formats.def) 将解码器绑定到具体类型和
联合体成员。分派包装函数只把对应成员传给执行函数。无需操作数的指令可以使用
`NONE`，此时跳过操作数提取，执行函数只接收上下文。

## 访存与退休

[exec_lw()](../src/target/riscv64/instr/i/exec.c) 通过 `exec_load()` 计算虚拟地址。
取指、读和写分别使用 [riscv_ifetch、riscv_load、riscv_store](../src/target/riscv64/local_include/access.h)。

```mermaid
flowchart LR
    A["CPU 访问 · vaddr_t"] --> B["有效特权、对齐"]
    B -->|Bare| D["PMP 检查"]
    B -->|Sv39| C["页表遍历"]
    C --> D
    D --> E["物理区域 · paddr_t"]
    E --> F["RAM 或 MMIO"]
```

[RISC-V 访问层](../src/target/riscv64/mmu/access.c) 将访问失败转换成对应的架构异常。
[页表遍历器](../src/target/riscv64/mmu/mmu.c) 对页表项的物理访问也要经过 PMP，
且只能落在 RAM。[物理内存层](../src/memory/paddr.c) 负责区域查找和字节传输。

若读到 `0x80000001`，执行函数直接写入 `x8 = 0xffffffff80000001`，
并返回成功。执行边界提交 [ExecContext](../include/cpu/exec.h) 的 `next_pc`：
本例为 `0x80000002`，换成普通 LW 则为 `0x80000004`。

若读取产生页故障，执行函数在写回前返回带有 `cause` 和 `tval` 的
`ExecResult`，保留原 `x8`。执行边界用原 PC 进入陷阱，不退休这条指令。
引擎的 `--steps` 统计推进次数，不能用它代替客户机的 `minstret`。
