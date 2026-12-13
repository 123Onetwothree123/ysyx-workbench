package RISCV
import chisel3._
import chisel3.util._
class mcycle extends Module {
  val io = IO(new Bundle {
    val WriteEnable = Input(Bool())
    val WriteHigh = Input(Bool())
    val WriteData = Input(UInt(32.W))
    val ReadDataLow = Output(UInt(32.W))
    val ReadDataHigh = Output(UInt(32.W))
  })
  val Counter = RegInit(0.U(64.W))
  val Incremented = Counter + 1.U
  val Written = Mux(
    io.WriteHigh,
    Cat(io.WriteData, Counter(31, 0)),
    Cat(Counter(63, 32), io.WriteData)
  )
  Counter := Mux(io.WriteEnable, Written, Incremented)
  io.ReadDataLow := Counter(31, 0)
  io.ReadDataHigh := Counter(63, 32)
}
