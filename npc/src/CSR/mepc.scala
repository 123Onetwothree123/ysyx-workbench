package RISCV
import chisel3._
import chisel3.util._
class mepc extends Module {
  val io = IO(new Bundle {
    val WriteEnable = Input(Bool())
    val WriteData = Input(UInt(32.W))
    val TrapRequest = Input(Bool())
    val TrapPC = Input(UInt(32.W))
    val ReadData = Output(UInt(32.W))
  })
  // C扩展我现在砍掉了，所以低两位都改成0
  def Align(value: UInt): UInt = Cat(value(31, 2), 0.U(2.W))
  val Register = RegInit(0.U(32.W))
  when(io.TrapRequest) {
    Register := Align(io.TrapPC)
  }.elsewhen(io.WriteEnable) {
    Register := Align(io.WriteData)
  }
  io.ReadData := Register
}
