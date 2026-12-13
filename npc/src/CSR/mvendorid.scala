package RISCV
import chisel3._
class mvendorid extends Module
{
  val io = IO(new Bundle {
    val ReadData = Output(UInt(32.W))
  })
  io.ReadData := 0x79737978.U(32.W)
}
