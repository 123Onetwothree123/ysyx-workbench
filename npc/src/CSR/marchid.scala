package RISCV
import chisel3._
class marchid extends Module
{
  val io = IO(new Bundle {
    val ReadData = Output(UInt(32.W))
  })
  io.ReadData := 26030103.U(32.W)
}
