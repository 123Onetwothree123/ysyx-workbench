package RISCV
import chisel3._
object CSROperation {
  val ReadWrite = "b01".U(2.W)
  val ReadSet = "b10".U(2.W)
  val ReadClear = "b11".U(2.W)
}
