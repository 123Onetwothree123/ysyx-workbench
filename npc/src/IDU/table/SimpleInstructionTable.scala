package RISCV
import chisel3._
import chisel3.util._
import chisel3.util.experimental.decode._
import ControlWord._

object SimpleInstructionTable {
  private val rows = Seq(
    (BitPat(InstructionType.JumpAndLink) ## BitPat("b???")) -> encode(
      ALUControl = ALUControl.add,
      ALUASelect = ALUASelect.ProgramCounter,
      ALUBSelect = ALUBSelect.immediate,
      IsJal = true,
      RegisterWrite = true,
      WritebackSelect = WritebackSelect.ProgramCounterPlusFour
    ),
    (BitPat(InstructionType.JumpAndLinkRegister) ## BitPat("b000")) -> encode(
      ALUControl = ALUControl.add,
      ALUBSelect = ALUBSelect.immediate,
      IsJalr = true,
      RegisterWrite = true,
      WritebackSelect = WritebackSelect.ProgramCounterPlusFour
    ),
    (BitPat(InstructionType.LoadUpperImmediate) ## BitPat("b???")) -> encode(
      ALUControl = ALUControl.add,
      ALUASelect = ALUASelect.zero,
      ALUBSelect = ALUBSelect.immediate,
      RegisterWrite = true
    ),
    (BitPat(InstructionType.AddUpperImmediateToProgramCounter) ## BitPat(
      "b???"
    )) -> encode(
      ALUControl = ALUControl.add,
      ALUASelect = ALUASelect.ProgramCounter,
      ALUBSelect = ALUBSelect.immediate,
      RegisterWrite = true
    )
  )
  val table = TruthTable(rows, encode(illegal = true))
}
