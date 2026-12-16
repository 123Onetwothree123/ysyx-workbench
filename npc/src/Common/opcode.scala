package RISCV
import chisel3._
object opcode {
  val OPCODE_Register = "b0110011".U(7.W)
  val OPCODE_Immediate = "b0010011".U(7.W)
  val OPCODE_Immediate_LOAD = "b0000011".U(7.W)
  val OPCODE_Immediate_jalr = "b1100111".U(7.W)
  val OPCODE_Store = "b0100011".U(7.W)
  val OPCODE_Branch = "b1100011".U(7.W)
  val OPCODE_UpperImmediate_lui = "b0110111".U(7.W)
  val OPCODE_UpperImmediate_auipc = "b0010111".U(7.W)
  val OPCODE_Jump = "b1101111".U(7.W)
  val OPCODE_System = "b1110011".U(7.W)
  val OPCODE_MiscMem = "b0001111".U(7.W)
}
