# Difftest 接入说明

本文档说明当前仓库中 `cpu-tests -> abstract-machine -> processor(verilator) -> refc(ref-so)` 的 difftest 接入方式，以及构建系统中最容易出问题的路径与配置。

---

## 0. 环境初始化

首次在新机器上使用前，先执行：

```bash
cd /path/to/ic-competition2
source ./init.sh
```

`init.sh` 会自动：

- 根据脚本所在目录设置 `IC_HOME`
- 设置 `IC_AM_HOME=$IC_HOME/abstract-machine`
- 将这两个变量写入 `~/.bashrc`
- 清理旧的本项目 `IC_*` 路径配置

当前只保留最小必要环境变量：

- `IC_HOME`
- `IC_AM_HOME`

其余路径都在各 Makefile 内由 `IC_HOME` 推导，不再额外写入环境变量。

---

## 1. 当前目标

希望支持如下用法：

```bash
cd $IC_HOME/cpu-tests
make ARCH=riscv32e-ysyxsoc ALL=add run
```

执行效果：

1. 在 `cpu-tests` 中生成测试镜像
2. 自动构建/更新 `refc/build/refc-ref.so`
3. 自动启动 `processor` 的 verilator 仿真
4. 自动加载 `refc-ref.so` 进行 difftest
5. 在 DUT 每条提交指令后，与 ref 做寄存器级比较
6. 一致则继续执行，不一致则 `ABORT`

---

## 2. 当前整体结构

### 2.1 DUT

- 路径：`$IC_HOME/processor`
- 仿真框架：`processor/sim/verilator`

### 2.2 Reference

- 路径：`$IC_HOME/refc`
- 产物：
  - `build/refc-sim`
  - `build/refc-ref.so`

其中：

- `refc-sim`：单独运行用
- `refc-ref.so`：给 RTL 仿真动态加载，作为 difftest reference

### 2.3 测试程序

- 路径：`$IC_HOME/cpu-tests`
- `mem-test` 已调整地址，避免覆盖镜像本身

---

## 3. 接入点总览

### 3.1 cpu-tests -> AM

文件：`cpu-tests/Makefile`

关键点：

```make
IC_HOME ?= $(abspath ..)
IC_AM_HOME ?= $(IC_HOME)/abstract-machine
AM_HOME := $(IC_AM_HOME)
```

生成 `Makefile.%` 时，会把 `IC_HOME / IC_AM_HOME / AM_HOME` 一起写入：

```make
IC_HOME = $(IC_HOME)
IC_AM_HOME = $(IC_AM_HOME)
AM_HOME = $(IC_AM_HOME)
include $(IC_AM_HOME)/Makefile
```

### 3.2 AM -> processor/refc

文件：`abstract-machine/scripts/riscv32e-ysyxsoc.mk`

关键点：

- `IC_AM_HOME` 由 `AM_HOME` 派生
- `PROCESSOR_HOME / REFC_HOME / DIFFTEST_REF_SO` 都由 `IC_HOME` 在 Makefile 内部推导
- `run` 规则会直接拉起 RTL + ref

核心形式：

```make
IC_AM_HOME ?= $(AM_HOME)
AM_HOME := $(IC_AM_HOME)
IC_HOME ?= $(abspath $(IC_AM_HOME)/..)
PROCESSOR_HOME := $(IC_HOME)/processor
REFC_HOME := $(IC_HOME)/refc
DIFFTEST_REF_SO := $(REFC_HOME)/build/refc-ref.so
```

### 3.3 processor -> difftest runtime

文件：`processor/scripts/verilator.mk`

关键点：

- `IC_HOME ?= $(abspath $(ROOT_DIR)/..)`
- `REFC_DIR ?= $(IC_HOME)/refc`
- `VERILATOR_SIM_IMAGE ?= $(IC_HOME)/alu-tests/build/alutest-riscv32e-ysyxsoc.bin`
- 有 ref-so 时自动开启：
  - `-DCONFIG_DIFFTEST=1`
  - `-ldl`
- 运行时自动追加：

```make
--diff=$(VERILATOR_SIM_REF_SO)
```

### 3.4 refc

文件：`refc/Makefile`

关键点：

- `IC_HOME ?= $(abspath $(ROOT_DIR)/..)`
- `IC_AM_HOME ?= $(IC_HOME)/abstract-machine`
- `CPU_TESTS_HOME ?= $(IC_HOME)/cpu-tests`
- `AM_HOME ?= $(IC_AM_HOME)`

同时：

- `refc-sim` 与 `refc-ref.so` 分离构建
- `refc-ref.so` 会带 `-DREF_DIFFTEST_SILENT`
- 这样 difftest 时 ref 不会重复打印串口字符

---

## 4. 当前 difftest 比较范围

当前已经生效的比较：

- ref 动态库加载
- ROM 镜像同步到 ref
- 提交点逐步执行
- PC 对齐
- 32 个 GPR 比较
- 不一致时立即终止

当前尚未扩展成更完整比较的部分：

- CSR 全量比较
- 内存副作用精细比较
- 更复杂异常/中断同步策略

因此，这是一版可用的寄存器级 difftest。

---

## 5. 运行方式

### 5.1 从 cpu-tests 直接跑 difftest

```bash
source $IC_HOME/init.sh
cd $IC_HOME/cpu-tests
make ARCH=riscv32e-ysyxsoc ALL=add run
```

或：

```bash
make ARCH=riscv32e-ysyxsoc ALL=min3 run
```

### 5.2 期望看到的关键信息

正常情况下日志中应出现：

```text
Difftest reference loaded from .../refc/build/refc-ref.so
Difftest: ON
HIT GOOD TRAP
PASS
```

如果只看到 `Difftest: ON`，但没有 `Difftest reference loaded from ...`，则说明只是编译打开了开关，不代表一定真正加载了 ref。

---

## 6. 当前 mismatch 输出说明

当前 difftest 在寄存器不一致时，会输出一段更清晰的报告，例如：

```text
========== DIFFTEST REGISTER MISMATCH ==========
  inst_id      : 14
  dut pc       : 0x30000048
  dut inst     : 0x00c78633
  dut asm      : add a2, a5, a2
  ref next pc  : 0x3000004c
  bad reg      : x12(a2)
  ref value    : 0x9ffffeb8
  dut value    : 0xa0000148
  delta(xor)   : 0x3ffffff0
====================================
```

字段说明：

- `inst_id`：当前 DUT 退休的第几条指令
- `dut pc`：当前出错指令的 DUT PC
- `dut inst`：当前指令机器码
- `dut asm`：当前指令的人类可读反汇编
- `ref next pc`：ref 执行完该条指令后的 PC
- `bad reg`：发生不一致的寄存器
- `ref value`：ref 中该寄存器的值
- `dut value`：DUT 中该寄存器的值
- `delta(xor)`：`ref value ^ dut value` 的结果，用来观察哪些 bit 不一致

注意：

- `delta(xor)` 不是数学减法差值
- 它是按位异或结果
- 某一位为 1 表示该位 ref/dut 不同，为 0 表示相同

当前内置反汇编已经覆盖常见 RV32 指令，包括：

- `add/sub/...`
- `mul/div/rem/...`
- `addi/andi/ori/...`
- `lb/lh/lw/lbu/lhu`
- `sb/sh/sw`
- `beq/bne/blt/bge/...`
- `jal/jalr`
- `lui/auipc`
- `ecall/ebreak/mret/csrrw/csrrs`

---

## 7. 如何关闭 DIFFTEST

### 7.1 结论

当前这条命令：

```bash
cd $IC_HOME/cpu-tests
make ARCH=riscv32e-ysyxsoc ALL=add run
```

**默认就是开启 difftest 的**，因为 `abstract-machine/scripts/riscv32e-ysyxsoc.mk` 的 `run` 规则会主动传入：

```make
VERILATOR_SIM_REF_SO=$(REFC_HOME)/build/refc-ref.so
```

所以：

- `cpu-tests ... run`：默认开启 difftest
- 想关闭 difftest：不要走这条自动 `run` 链，而是手动调用 `processor/verilator-sim`

### 7.2 关闭 difftest 的推荐方法

先只生成镜像：

```bash
source $IC_HOME/init.sh
cd $IC_HOME/cpu-tests
make ARCH=riscv32e-ysyxsoc ALL=add image
```

然后手动启动 RTL 仿真，但**不要传 `VERILATOR_SIM_REF_SO`**：

```bash
cd $IC_HOME/processor
make verilator-sim VERILATOR_SIM_IMAGE=$IC_HOME/cpu-tests/build/add-riscv32e-ysyxsoc.bin
```

这样运行时：

- 不会传 `--diff=...`
- 不会定义 `CONFIG_DIFFTEST`
- 即为“纯 RTL 仿真，不做差分”

### 7.3 判断是否真的关闭了 DIFFTEST

运行日志里如果看到：

```text
Difftest: OFF
```

就说明当前没有开启 difftest。

如果看到：

```text
Difftest: ON
```

则说明当前仍然在做差分。

---

## 8. 已修复的典型问题

### 8.1 `AM_HOME` / 工程路径硬编码

修复方式：

- 用 `init.sh` 写入 `IC_HOME` 和 `IC_AM_HOME`
- 其它路径由 Makefile 内部推导

### 8.2 `REFC_HOME` 跑到旧工程

现象：

```text
make[2]: *** /home/zzj/prj/ic-competition/refc: No such file or directory
```

根因：旧的环境变量残留。

修复方式：

- `init.sh` 清理旧 `IC_*` 项
- 构建系统统一以当前 `IC_HOME` 推导路径

### 8.3 `-march=rv32e_zicsr` 不被当前编译器接受

修复为：

```make
-march=rv32e -mabi=ilp32e
```

### 8.4 `riscv64-unknown-elf-gcc` 缺少标准头文件

修复方式：

- 自动优先尝试 `riscv64-unknown-elf-`
- 不行则回退到 `riscv64-linux-gnu-`

### 8.5 递归 make 时 `AM_HOME` 丢失

修复方式：

```make
export AM_HOME
```

### 8.6 `HHeelllloo,,  WWoorrlldd!!`

根因：DUT 和 ref 都在打印 UART。

修复方式：

- `refc-ref.so` 单独带 `-DREF_DIFFTEST_SILENT`
- `refc-sim` 保持可打印

---

## 9. 当前最容易出问题的路径/构建点

### 9.1 `cpu-tests/Makefile`

重点看：

- `IC_HOME`
- `IC_AM_HOME`
- 生成的 `Makefile.%`

### 9.2 `abstract-machine/scripts/riscv32e-ysyxsoc.mk`

重点看：

- `IC_AM_HOME`
- `IC_HOME`
- `PROCESSOR_HOME`
- `REFC_HOME`
- `DIFFTEST_REF_SO`

### 9.3 `processor/scripts/verilator.mk`

重点看：

- `IC_HOME`
- `REFC_DIR`
- `VERILATOR_SIM_REF_SO`
- `VERILATOR_SIM_IMAGE`

### 9.4 `refc/Makefile`

重点看：

- `IC_HOME`
- `IC_AM_HOME`
- `CPU_TESTS_HOME`
- `AM_HOME`

---

## 10. 快速排查 checklist

1. 先执行：

```bash
source ./init.sh
```

2. 看看环境变量是否正确：

```bash
echo $IC_HOME
echo $IC_AM_HOME
```

3. 跑测试后确认日志中同时出现：

```text
Difftest reference loaded from ...
Difftest: ON
```

4. 若路径跑偏，优先检查：

- `~/.bashrc` 中的 `ic-competition2 env` block
- `cpu-tests/Makefile`
- `abstract-machine/scripts/riscv32e-ysyxsoc.mk`

5. 若怀疑是“假 ON”，检查：

- `processor/sim/verilator/src/debugger/difftest.cpp`
- `engine_exec.cpp` 是否每步调用 `difftest_step()`

6. 若想关闭 difftest，不要直接用 `cpu-tests ... run`，而应手动启动：

```bash
cd $IC_HOME/processor
make verilator-sim VERILATOR_SIM_IMAGE=...
```

---

## 11. 已验证通过的命令

```bash
source /home/zzj/prj/ic-competition2/init.sh
cd /home/zzj/prj/ic-competition2/cpu-tests
make ARCH=riscv32e-ysyxsoc ALL=add run
make ARCH=riscv32e-ysyxsoc ALL=min3 run
```

其中：

- `add` 已通过
- `min3` 已通过
- `min3` 的重复 `Hello, World!` 输出问题已修复
- 故意篡改 `ref` 后，已验证 mismatch 报告会输出具体寄存器、PC、指令和反汇编