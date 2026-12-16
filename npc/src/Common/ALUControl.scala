package RISCV
import chisel3._
object ALUControl {
  val add = 0.U(4.W)
  val subtract = 1.U(4.W)
  val ShiftLeftLogical = 2.U(4.W)
  val SetLessThan = 3.U(4.W)
  val SetLessThanUnsigned = 4.U(4.W)
  val ExclusiveOr = 5.U(4.W)
  val ShiftRightLogical = 6.U(4.W)
  val ShiftRightArithmetic = 7.U(4.W)
  val or = 8.U(4.W)
  val and = 9.U(4.W)
}
