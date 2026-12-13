package RISCV
import chisel3._
import chisel3.util._
class mtvec extends Module {
  val io = IO(new Bundle {
    val WriteEnable = Input(Bool())
    val WriteData = Input(UInt(32.W))
    val ReadData = Output(UInt(32.W))
  })
  val Mode = Mux(io.WriteData(1, 0) === 1.U, 1.U(2.W), 0.U(2.W))
  val Legalized = Cat(io.WriteData(31, 2), Mode)
  val Register = RegInit(0.U(32.W))
  when(io.WriteEnable) {
    Register := Legalized
  }
  io.ReadData := Register
}
