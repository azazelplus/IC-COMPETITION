package board.verilator

import chisel3._
import chisel3.util._
import bus.{AXI4LiteChannels, AXI4LiteSlave}
import core.Parameters

class UART extends Module {
  val io = IO(new Bundle {
    val channels =
      Flipped(new AXI4LiteChannels(Parameters.AddrBits, Parameters.DataBits))
  })

  val slave = Module(
    new AXI4LiteSlave(Parameters.AddrBits, Parameters.DataBits)
  )
  slave.io.channels <> io.channels

  slave.io.bundle.readValid := true.B
  slave.io.bundle.readData := 0.U

  val writePrev = RegNext(slave.io.bundle.write, false.B)
  when(slave.io.bundle.write && !writePrev) {
    printf("%c", slave.io.bundle.writeData(7, 0))
  }
}
