package RISCV
import chisel3._
object InstructionType {
  val RegisterOperation = 0.U(4.W)
  val ImmediateOperation = 1.U(4.W)
  val LoadOperation = 2.U(4.W)
  val StoreOperation = 3.U(4.W)
  val BranchOperation = 4.U(4.W)
  val JumpAndLink = 5.U(4.W)
  val JumpAndLinkRegister = 6.U(4.W)
  val LoadUpperImmediate = 7.U(4.W)
  val AddUpperImmediateToProgramCounter = 8.U(4.W)
  val SystemOperation = 9.U(4.W)
  val MiscellaneousMemoryOperation = 10.U(4.W)
  val illegal = 15.U(4.W)
}
