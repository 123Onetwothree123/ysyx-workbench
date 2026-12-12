package RISCV
import chisel3._
class AXI4IO extends Bundle {
  // AW
  val awready = Input(Bool())
  val awvalid = Output(Bool())
  val awid = Output(UInt(4.W))
  val awaddr = Output(UInt(32.W))
  val awlen = Output(UInt(8.W))
  val awsize = Output(UInt(3.W))
  val awburst = Output(UInt(2.W))
  val awlock = Output(Bool())
  val awcache = Output(UInt(4.W))
  val awprot = Output(UInt(3.W))
  val awqos = Output(UInt(4.W))
  // W
  val wready = Input(Bool())
  val wvalid = Output(Bool())
  val wdata = Output(UInt(32.W))
  val wstrb = Output(UInt(4.W))
  val wlast = Output(Bool())
  // B
  val bready = Output(Bool())
  val bvalid = Input(Bool())
  val bid = Input(UInt(4.W))
  val bresp = Input(UInt(2.W))
  // AR
  val arready = Input(Bool())
  val arvalid = Output(Bool())
  val arid = Output(UInt(4.W))
  val araddr = Output(UInt(32.W))
  val arlen = Output(UInt(8.W))
  val arsize = Output(UInt(3.W))
  val arburst = Output(UInt(2.W))
  val arlock = Output(Bool())
  val arcache = Output(UInt(4.W))
  val arprot = Output(UInt(3.W))
  val arqos = Output(UInt(4.W))
  // R
  val rready = Output(Bool())
  val rvalid = Input(Bool())
  val rid = Input(UInt(4.W))
  val rdata = Input(UInt(32.W))
  val rresp = Input(UInt(2.W))
  val rlast = Input(Bool())
}
