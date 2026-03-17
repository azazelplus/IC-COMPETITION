# refc

一个独立的 C 参考模拟器：

- **框架层面**对齐 `processor/sim/verilator`：保留 `engine/cpu/memory` 结构、ROM/RAM/MMIO 地址布局、`--image/--output` 运行方式；
- **执行层面**复用 NEMU `riscv32/inst.c` 的解释执行逻辑，并保留 difftest 常用导出接口。

## 目录

- `src/engine.c`：参数解析、启动/退出流程
- `src/cpu.c`：执行循环与停机判断（沿用 `jal x0, 0` + `a0` 作为 trap）
- `src/memory.c`：ROM/RAM/UART/RTC 的最小内存与设备模型
- `src/isa/inst.c`：从 NEMU 精简抽出的 RISC-V32 解释执行逻辑
- `src/difftest.c`：`difftest_init/memcpy/regcpy/exec/raise_intr`
- `tests/mem-test.c`：本地覆盖版，避免从 `0xa0000000` 起覆盖自身代码/数据

## 构建

```bash
cd /home/zzj/prj/ic-competition2/refc
make
```

产物：

- `build/refc-sim`：独立可执行模拟器
- `build/refc-ref.so`：difftest 参考模型动态库

## 运行已有 cpu-tests

默认复用：

- 测试源码：`/home/zzj/prj/ic-competition2/cpu-tests`
- AM：`/home/zzj/prj/ic-competition2/abstract-machine`

例如：

```bash
make test-run TEST=add
make test-run TEST=mem-test
```

也可以先只生成镜像：

```bash
make test-bin TEST=sum
```

## 直接运行 bin

```bash
make run IMAGE=/path/to/program.bin
```
