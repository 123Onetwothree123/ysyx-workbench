package RISCV
import chisel3._
object BranchControl {
  val equal = "b000".U(3.W)
  val NotEqual = "b001".U(3.W)
  val LessThan = "b100".U(3.W)
  val GreaterThanOrEqual = "b101".U(3.W)
  val LessThanUnsigned = "b110".U(3.W)
  val GreaterThanOrEqualUnsigned = "b111".U(3.W)
}
