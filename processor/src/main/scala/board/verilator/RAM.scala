package board.verilator

import chisel3._
import chisel3.util._
import bus.{AXI4LiteChannels, AXI4LiteSlave}
import core.Parameters

class RAM extends Module {
  val io = IO(new Bundle {
    val channels = Flipped(new AXI4LiteChannels(Parameters.AddrBits, Parameters.DataBits))
  })

  val slave = Module(new AXI4LiteSlave(Parameters.AddrBits, Parameters.DataBits))
  slave.io.channels <> io.channels

  val mem = SyncReadMem(Parameters.MemorySizeInWords, Vec(Parameters.WordSize, UInt(8.W)))

  val wordAddress = slave.io.bundle.address(31, 2)

  val rdata = mem.read(wordAddress, slave.io.bundle.read)
  slave.io.bundle.readData := rdata.asUInt

  val writeData = slave.io.bundle.writeData
  val writeStrobe = slave.io.bundle.writeStrobe
  val wdataVec = VecInit(Seq.tabulate(Parameters.WordSize)(i => writeData(8 * i + 7, 8 * i)))

  when(slave.io.bundle.write) {
    mem.write(wordAddress, wdataVec, writeStrobe)
  }

  slave.io.bundle.readValid := true.B
}
