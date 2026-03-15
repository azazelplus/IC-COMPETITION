// ARTIX-7 XC7A35TFGG484-2 (MicroPhase A7 Lite) board target.
// 提供的Top把cpu+peripheral+bus+device+io_pin连接起来...
// Clock: 50 MHz (CLK_50M, pin J19)
// Reset: active-high (RESET, pin L18)
// UART: UART_TX (V2), UART_RX (U2)
// LEDs: LED1 (M18), LED2 (N18)

// 板级包声明. 对应目录`src/main/scala/board/a7lite/`
package board.a7lite

import chisel3._
import chisel3.util._
import _root_.circt.stage.ChiselStage

// 导入项目自身模块
import core._
import peripheral.{DummySlave, InstructionROM, Memory, ROMLoader, Timer, Uart}
import bus.{BusArbiter, BusSwitch}
import core.CPU //五级流水线 RV32I 核心

// 硬件状态机枚举. `Value`方法会创建一个新的枚举值, 从0开始自动分配编码
object BootStates extends ChiselEnum {
  val Init, Loading, Finished = Value
}

class Top extends Module {
  // A7LITE_BIN是要烧录的bin文件. 在a7lite.mk中定义, 通过环境变量传递给sbt进程.
  val binaryFilename = sys.env("A7LITE_BIN")

  val io = IO(new Bundle {
    // UART串口, 1bit各一条线
    val tx = Output(Bool())
    val rx = Input(Bool())

    // 2bit输出连接到LED1(M18)和LED2(N18), 用于显示boot状态.
    val led = Output(UInt(2.W))
  })

  // boot状态寄存器, 初始值为Init状态, 即0, 这里chisel自动推导boot_state宽度为2.
  val boot_state = RegInit(BootStates.Init)

  // LED1 shows bit-0 of boot_state, LED2 shows bit-1 (steady on = Finished)
  // .asUInt(a,b)方法将有类型的ChiselEnum转换为无类型的UInt, 并提取位数(a,b).
  io.led := boot_state.asUInt(1, 0)

  val uart = Module(new Uart(50000000, 115200))
  io.tx := uart.io.txd
  uart.io.rxd := io.rx

  val cpu = Module(new CPU)
  val mem = Module(new Memory(Parameters.MemorySizeInWords))
  val timer = Module(new Timer)
  val dummy = Module(new DummySlave)
  val bus_arbiter = Module(new BusArbiter)
  val bus_switch = Module(new BusSwitch)

  val instruction_rom = Module(new InstructionROM(binaryFilename))
  val rom_loader = Module(new ROMLoader(instruction_rom.capacity))

  bus_arbiter.io.bus_request(0) := true.B

  bus_switch.io.master <> cpu.io.axi4_channels
  bus_switch.io.address := cpu.io.bus_address
  for (i <- 0 until Parameters.SlaveDeviceCount) {
    bus_switch.io.slaves(i) <> dummy.io.channels
  }

  rom_loader.io.load_address := Parameters.EntryAddress
  rom_loader.io.load_start := false.B
  rom_loader.io.rom_data := instruction_rom.io.data
  instruction_rom.io.address := rom_loader.io.rom_address

  cpu.io.stall_flag_bus := true.B
  cpu.io.instruction_valid := false.B
  bus_switch.io.slaves(0) <> mem.io.channels
  rom_loader.io.channels <> dummy.io.channels

  switch(boot_state) {
    is(BootStates.Init) {
      rom_loader.io.load_start := true.B
      boot_state := BootStates.Loading
      rom_loader.io.channels <> mem.io.channels
      bus_switch.io.slaves(0) <> dummy.io.channels
    }
    is(BootStates.Loading) {
      rom_loader.io.load_start := false.B
      rom_loader.io.channels <> mem.io.channels
      bus_switch.io.slaves(0) <> dummy.io.channels
      when(rom_loader.io.load_finished) {
        boot_state := BootStates.Finished
      }
    }
    is(BootStates.Finished) {
      cpu.io.stall_flag_bus := false.B
      cpu.io.instruction_valid := true.B
    }
  }

  bus_switch.io.slaves(2) <> uart.io.channels
  bus_switch.io.slaves(4) <> timer.io.channels

  cpu.io.interrupt_flag := Cat(
    uart.io.signal_interrupt,
    timer.io.signal_interrupt
  )

  cpu.io.debug_read_address := 0.U
  mem.io.debug_read_address := 0.U
}

// 对象VerilogGenerator. 生成Verilog文件，输出到`A7LITE_GEN_DIR`目录
object VerilogGenerator extends App {
  val outDir = sys.env.getOrElse("A7LITE_GEN_DIR", "build")
  java.nio.file.Files.createDirectories(java.nio.file.Paths.get(outDir))
  val verilog = ChiselStage.emitSystemVerilog(
    new Top(),
    firtoolOpts = Array(
      "-disable-all-randomization", // 关闭寄存器/存储器随机初始化逻辑, 让输出更接近综合电路
      "-strip-debug-info", // 去除调试元信息, 精简生成的 RTL
      "-lowering-options=disallowLocalVariables" // 避免生成局部变量, 提高部分工具链兼容性
      // "--disable-layers=Verification" // 禁用 Verification 层, 避免附带 assert/assume/cover 相关层文件
    )
  )
  java.nio.file.Files.write(
    java.nio.file.Paths.get(outDir, "Top.sv"),
    verilog.getBytes(java.nio.charset.StandardCharsets.UTF_8)
  )
}
