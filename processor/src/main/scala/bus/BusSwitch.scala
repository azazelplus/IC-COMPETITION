package bus

import chisel3._
import peripheral.DummyMaster
import core.Parameters

class BusSwitch extends Module {
  val io = IO(new Bundle {
    val address = Input(UInt(Parameters.AddrWidth))
    val slaves  = Vec(Parameters.SlaveDeviceCount, new AXI4LiteChannels(Parameters.AddrBits, Parameters.DataBits))
    val master  = Flipped(new AXI4LiteChannels(Parameters.AddrBits, Parameters.DataBits))
  })
  val dummy = Module(new DummyMaster)

  val read_index_reg = RegInit(0.U(Parameters.SlaveDeviceCountBits.W))
  val read_index = WireDefault(read_index_reg)
  when(io.master.read_address_channel.ARVALID) {
    read_index := io.master.read_address_channel.ARADDR(Parameters.AddrBits - 1, Parameters.AddrBits - Parameters.SlaveDeviceCountBits)
    read_index_reg := read_index
  }

  val write_index_reg = RegInit(0.U(Parameters.SlaveDeviceCountBits.W))
  val write_index = WireDefault(write_index_reg)
  when(io.master.write_address_channel.AWVALID) {
    write_index := io.master.write_address_channel.AWADDR(Parameters.AddrBits - 1, Parameters.AddrBits - Parameters.SlaveDeviceCountBits)
    write_index_reg := write_index
  }

  for (i <- 0 until Parameters.SlaveDeviceCount) {
    io.slaves(i).read_address_channel <> dummy.io.channels.read_address_channel
    io.slaves(i).read_data_channel <> dummy.io.channels.read_data_channel
    io.slaves(i).write_address_channel <> dummy.io.channels.write_address_channel
    io.slaves(i).write_data_channel <> dummy.io.channels.write_data_channel
    io.slaves(i).write_response_channel <> dummy.io.channels.write_response_channel

    when(read_index === i.U) {
      io.slaves(i).read_address_channel <> io.master.read_address_channel
      io.slaves(i).read_data_channel <> io.master.read_data_channel
    }
    when(write_index === i.U) {
      io.slaves(i).write_address_channel <> io.master.write_address_channel
      io.slaves(i).write_data_channel <> io.master.write_data_channel
      io.slaves(i).write_response_channel <> io.master.write_response_channel
    }
  }

  io.master.read_address_channel <> io.slaves(read_index).read_address_channel
  io.master.read_data_channel <> io.slaves(read_index).read_data_channel
  
  io.master.write_address_channel <> io.slaves(write_index).write_address_channel
  io.master.write_data_channel <> io.slaves(write_index).write_data_channel
  io.master.write_response_channel <> io.slaves(write_index).write_response_channel
}
