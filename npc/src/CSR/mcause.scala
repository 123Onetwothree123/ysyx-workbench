package RISCV
import chisel3._
class mcause extends Module {
  val io = IO(new Bundle {
    val WriteEnable = Input(Bool())
    val WriteData = Input(UInt(32.W))
    val TrapRequest = Input(Bool())
    val TrapCause = Input(UInt(32.W))
    val ReadData = Output(UInt(32.W))
  })
  val Register = RegInit(0.U(32.W))
  when(io.TrapRequest) {
    Register := io.TrapCause
  }.elsewhen(io.WriteEnable) {
    Register := io.WriteData
  }
  io.ReadData := Register
}
