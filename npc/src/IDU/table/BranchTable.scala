package RISCV
import chisel3._
import chisel3.util._
import chisel3.util.experimental.decode._
import ControlWord._
object BranchTable {
  private val rows = Seq(
    BitPat("b000") -> encode(
      ALUControl = ALUControl.add,
      ALUASelect = ALUASelect.ProgramCounter,
      ALUBSelect = ALUBSelect.immediate,
      BranchControl = BranchControl.equal,
      IsBranch = true
    ),
    BitPat("b001") -> encode(
      ALUControl = ALUControl.add,
      ALUASelect = ALUASelect.ProgramCounter,
      ALUBSelect = ALUBSelect.immediate,
      BranchControl = BranchControl.NotEqual,
      IsBranch = true
    ),
    BitPat("b100") -> encode(
      ALUControl = ALUControl.add,
      ALUASelect = ALUASelect.ProgramCounter,
      ALUBSelect = ALUBSelect.immediate,
      BranchControl = BranchControl.LessThan,
      IsBranch = true
    ),
    BitPat("b101") -> encode(
      ALUControl = ALUControl.add,
      ALUASelect = ALUASelect.ProgramCounter,
      ALUBSelect = ALUBSelect.immediate,
      BranchControl = BranchControl.GreaterThanOrEqual,
      IsBranch = true
    ),
    BitPat("b110") -> encode(
      ALUControl = ALUControl.add,
      ALUASelect = ALUASelect.ProgramCounter,
      ALUBSelect = ALUBSelect.immediate,
      BranchControl = BranchControl.LessThanUnsigned,
      IsBranch = true
    ),
    BitPat("b111") -> encode(
      ALUControl = ALUControl.add,
      ALUASelect = ALUASelect.ProgramCounter,
      ALUBSelect = ALUBSelect.immediate,
      BranchControl = BranchControl.GreaterThanOrEqualUnsigned,
      IsBranch = true
    )
  )
  val table = TruthTable(rows, encode(illegal = true))
}
