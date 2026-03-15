package board.verilator

import chisel3._
import chisel3.util._
import bus.{AXI4LiteChannels, AXI4LiteSlave}
import core.Parameters

class ROMBlackBox extends ExtModule {
  val io = FlatIO(new Bundle {
    val clk = Input(Clock())
    val read = Input(Bool())
    val addr = Input(UInt(32.W))
    val rdata = Output(UInt(32.W))
  })

  setInline(
    "ROMBlackBox.v",
    """module ROMBlackBox(
      |  input clk,
      |  input read,
      |  input [31:0] addr,
      |  output reg [31:0] rdata
      |);
      |  import "DPI-C" function void rom_read(input int raddr, output int rdata);
      |  
      |  always @(posedge clk) begin
      |    if (read) begin
      |      rom_read(addr, rdata);
      |    end
      |  end
      |endmodule
      |""".stripMargin
  )
}

class ROM extends Module {
  val io = IO(new Bundle {
    val channels =
      Flipped(new AXI4LiteChannels(Parameters.AddrBits, Parameters.DataBits))
  })

  val slave = Module(
    new AXI4LiteSlave(Parameters.AddrBits, Parameters.DataBits)
  )
  slave.io.channels <> io.channels

  val rom_bb = Module(new ROMBlackBox)
  rom_bb.io.clk := clock
  rom_bb.io.read := slave.io.bundle.read
  rom_bb.io.addr := slave.io.bundle.address

  slave.io.bundle.readData := rom_bb.io.rdata
  slave.io.bundle.readValid := true.B
}
