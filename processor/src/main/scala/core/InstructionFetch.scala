// Copyright 2021 Howard Lau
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

package core

import chisel3._
import chisel3.util.MuxCase
import core.InstructionsNop

object ProgramCounter {
  val EntryAddress = Parameters.EntryAddress
}

class IFDebugInfo extends Bundle {
  // 以下注释适用于其它模块的 **DebugInfo
  // begin在相应阶段的第一个周期拉高，end在取指阶段的最后一个周期拉高
  // 对于相同的inst_id，只有本阶段第一次begin拉高是有效的，这意味着begin可以选择持续拉高，等同于inst_id变化时立即进入相应阶段
  // 所有指令都有取指、译码、执行、访存、写回五个阶段，若一条指令在译码未结束时，执行阶段的inst_id就已经变化且begin已拉高，
  // 这时会忽略执行阶段的begin信号，继续追踪译码阶段，这意味着在A阶段未结束时，我们不必考虑后续阶段inst_id和begin信号的先后顺序，
  // 在begin拉高后end的第一次拉高表示指令完成了当前阶段
  // 在后续周期，end可以保持继续拉高，但没有任何意义
  // begin和end可以同时拉高，表示指令在当前阶段只会消耗一个周期
  val begin = Bool()
  val end = Bool()
  // 当前指令的ID，从0开始递增，每条指令具有唯一的ID，可以用来在仿真环境中跟踪指令流
  // inst_id在IF阶段生成，后续阶段通过流水线寄存器传递
  // 我们约定inst_id在begin拉高时有效
  val inst_id = UInt(64.W)
  // 当前阶段的其它信息，我们约定这些信号在end拉高时有效
  val pc = UInt(Parameters.AddrWidth) // 当前指令的地址
  val inst = UInt(Parameters.InstructionWidth) // 当前指令的内容
}

class InstructionFetch extends Module {
  val io = IO(new Bundle {
    val stall_flag_ctrl = Input(Bool())
    val jump_flag_id = Input(Bool())
    val jump_address_id = Input(UInt(Parameters.AddrWidth))
    val instruction_valid = Input(Bool())

    val bus_request = Output(Bool())
    val bus_address = Output(UInt(Parameters.AddrWidth))
    val bus_data = Input(UInt(Parameters.InstructionWidth))
    val bus_read = Output(Bool())

    val ctrl_stall_flag = Output(Bool())
    val id_instruction_address = Output(UInt(Parameters.AddrWidth))
    val id_instruction = Output(UInt(Parameters.InstructionWidth))

    // 用于将当前模块执行状态同步到仿真环境，以便在仿真环境中观察指令流
    // 为了在综合时把这些信号自动优化掉
    // 不要在模块内使用debug信号驱动非debug信号
    // 但是在debug信号内可以进行逻辑运算
    val debugInfo = Output(new IFDebugInfo)
  })
  val pending_jump = RegInit(false.B)
  val pc = RegInit(ProgramCounter.EntryAddress)
  io.bus_read := true.B
  io.bus_request := true.B

  pc := MuxCase(
    pc + 4.U,
    IndexedSeq(
      io.jump_flag_id -> io.jump_address_id,
      io.stall_flag_ctrl -> pc
    )
  )
  when(!io.instruction_valid) {
    when(io.jump_flag_id) {
      pending_jump := true.B
    }
  }
  when(io.instruction_valid) {
    when(pending_jump) {
      pending_jump := false.B
    }
  }
  io.id_instruction := Mux(
    io.instruction_valid && !io.jump_flag_id && !pending_jump,
    io.bus_data,
    InstructionsNop.nop
  )
  io.ctrl_stall_flag := !io.instruction_valid || pending_jump
  io.id_instruction_address := pc
  io.bus_address := pc

  // 复位拉低或pc切换时一次取指开始
  val resetFall = RegNext(reset.asBool) && !reset.asBool
  val pcChange = RegNext(!io.stall_flag_ctrl)
  io.debugInfo.begin := resetFall || pcChange
  // 一种简洁的判断指令是否结束某个阶段的方式：
  // 若该模块有输出vaild信号，vaild拉高的第一个周期意味着本阶段结束
  // 若该模块没有输出vaild信号，这个模块就一定会有一种安全的默认输出
  // 若输出不是默认安全输出了，那么就说明产生了有效数据，也就是指令结束了这个阶段
  io.debugInfo.end := io.id_instruction =/= InstructionsNop.nop
  // 模块输出debug信息的方式：直接将模块内debug信息引到顶层模块的IO口上，仿真环境通过监视这些IO口来获取模块的执行状态
  // 由于chisel的总线比较方便，这种实现方式并不会带来太多重复性代码
  // 相比之下dpic机制要写很多verilog代码，还要在c代码写接口函数，函数的调用时序有时也难以处理
  io.debugInfo.pc := io.id_instruction_address
  io.debugInfo.inst := io.id_instruction
  val debug_instid = RegInit(0.U(64.W))
  when(io.debugInfo.end) {
    debug_instid := debug_instid + 1.U
  }
  io.debugInfo.inst_id := debug_instid
}
