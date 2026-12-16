package RISCV
import chisel3._
object ALUASelect {
  val register = 0.U(2.W)
  val ProgramCounter = 1.U(2.W)
  val zero = 2.U(2.W)
}
