// Copyright 2022 Howard Lau
//
// Licensed under the Apache License, Version 2.0 (the "License");
// you may not use this file except in compliance with the License.
// You may obtain a copy of the License at
//
//     http://www.apache.org/licenses/LICENSE-2.0
//
// Unless required by applicable law or agreed to in writing, software
// distributed under the License is distributed on an "AS IS" BASIS,
// WITHOUT WARRANTIES OR CONDITIONS OF ANY KIND, either express or implied.
// See the License for the specific language governing permissions and
// limitations under the License.

package board.verilator

import chisel3._
import chisel3.util._
import _root_.circt.stage.ChiselStage

import bus._
import core._
import peripheral.DummySlave

class Top extends Module {

  val io = IO(new Bundle {
    val signalInterrupt = Input(Bool())

    val ifDebugInfo = Output(new IFDebugInfo)
    val idDebugInfo = Output(new IDDebugInfo)
    val exDebugInfo = Output(new EXDebugInfo)
    val lsDebugInfo = Output(new LSDebugInfo)
    val wbDebugInfo = Output(new WBDebugInfo)
    val debugReadAddress = Input(UInt(Parameters.PhysicalRegisterAddrWidth))
    val debugReadData = Output(UInt(Parameters.DataWidth))
  })

  val sync_reset = RegNext(reset.asBool) || reset.asBool

  val rom = withReset(sync_reset) { Module(new ROM) }
  val ram = withReset(sync_reset) { Module(new RAM) }
  val uart = withReset(sync_reset) { Module(new UART) }

  val cpu = withReset(sync_reset) { Module(new CPU) }
  val dummy = withReset(sync_reset) { Module(new DummySlave) }
  val bus_arbiter = withReset(sync_reset) { Module(new BusArbiter) }
  val bus_switch = withReset(sync_reset) { Module(new BusSwitch) }

  bus_arbiter.io.bus_request(0) := true.B

  bus_switch.io.master <> cpu.io.axi4_channels
  bus_switch.io.address := cpu.io.bus_address
  for (i <- 0 until Parameters.SlaveDeviceCount) {
    bus_switch.io.slaves(i) <> dummy.io.channels
  }

  cpu.io.stall_flag_bus := false.B
  cpu.io.instruction_valid := true.B
  cpu.io.debug_read_address := io.debugReadAddress
  bus_switch.io.slaves(0) <> uart.io.channels
  bus_switch.io.slaves(1) <> rom.io.channels
  bus_switch.io.slaves(5) <> ram.io.channels

  cpu.io.interrupt_flag := io.signalInterrupt
  io.debugReadData := cpu.io.debug_read_data
  io.ifDebugInfo := cpu.io.ifDebugInfo
  io.idDebugInfo := cpu.io.idDebugInfo
  io.exDebugInfo := cpu.io.exDebugInfo
  io.lsDebugInfo := cpu.io.lsDebugInfo
  io.wbDebugInfo := cpu.io.wbDebugInfo
}

object VerilogGenerator extends App {
  val outDir = sys.env.getOrElse("VERILATOR_GEN_DIR", "build")
  ChiselStage.emitSystemVerilogFile(
    new Top(),
    Array(
      "--target-dir",
      outDir,
      "--split-verilog"
    ),
    Array(
      "-lowering-options=disallowLocalVariables"
    )
  )
}
