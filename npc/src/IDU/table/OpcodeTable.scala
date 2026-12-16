package RISCV
import chisel3._
import chisel3.util._
import chisel3.util.experimental.decode._
import opcode._
object OpcodeTable {
  private val rows = Seq(
    BitPat(OPCODE_Register) -> BitPat(InstructionType.RegisterOperation),
    BitPat(OPCODE_Immediate) -> BitPat(InstructionType.ImmediateOperation),
    BitPat(OPCODE_Immediate_LOAD) -> BitPat(InstructionType.LoadOperation),
    BitPat(OPCODE_Immediate_jalr) -> BitPat(
      InstructionType.JumpAndLinkRegister
    ),
    BitPat(OPCODE_Store) -> BitPat(InstructionType.StoreOperation),
    BitPat(OPCODE_Branch) -> BitPat(InstructionType.BranchOperation),
    BitPat(OPCODE_UpperImmediate_lui) -> BitPat(
      InstructionType.LoadUpperImmediate
    ),
    BitPat(OPCODE_UpperImmediate_auipc) -> BitPat(
      InstructionType.AddUpperImmediateToProgramCounter
    ),
    BitPat(OPCODE_Jump) -> BitPat(InstructionType.JumpAndLink),
    BitPat(OPCODE_System) -> BitPat(InstructionType.SystemOperation),
    BitPat(OPCODE_MiscMem) -> BitPat(
      InstructionType.MiscellaneousMemoryOperation
    )
  )
  val table = TruthTable(rows, BitPat(InstructionType.illegal))
}
