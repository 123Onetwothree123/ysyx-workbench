package RISCV
import chisel3._
import chisel3.util._
class IDUIO extends Bundle {
  val in = Flipped(Decoupled(new IFUMessage))
  val out = Decoupled(new IDUMessage)
  val stall = Input(Bool()) // 我是真的不知道该怎么去设计，这个是留给load-use和CSR RAW阻塞的
  // GPR
  val ReadAddress1 = Output(UInt(5.W))
  val ReadAddress2 = Output(UInt(5.W))
  val ReadData1 = Input(UInt(32.W))
  val ReadData2 = Input(UInt(32.W))
}
class IDU extends Module {
  val io = IO(new IDUIO)
  io := DontCare
}
