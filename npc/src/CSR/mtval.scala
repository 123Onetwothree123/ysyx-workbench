package RISCV
import chisel3._
class mtval extends Module {
  val io = IO(new Bundle {
    val WriteEnable = Input(Bool())
    val WriteData = Input(UInt(32.W))
    val TrapRequest = Input(Bool())
    val TrapTval = Input(UInt(32.W))
    val ReadData = Output(UInt(32.W))
  })
  val Register = RegInit(0.U(32.W))
  when(io.TrapRequest) {
    Register := io.TrapTval
  }.elsewhen(io.WriteEnable) {
    Register := io.WriteData
  }
  io.ReadData := Register
}
