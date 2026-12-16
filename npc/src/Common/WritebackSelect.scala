package RISCV
import chisel3._
object WritebackSelect {
  val ALUResult = 0.U(2.W)
  val LoadData = 1.U(2.W)
  val CSRReadData = 2.U(2.W)
  val ProgramCounterPlusFour = 3.U(2.W)
}
