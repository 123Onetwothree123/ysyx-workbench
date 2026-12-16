package RISCV
import chisel3._
object MemoryWidth {
  val byte = 0.U(2.W)
  val halfword = 1.U(2.W)
  val word = 2.U(2.W)
}
