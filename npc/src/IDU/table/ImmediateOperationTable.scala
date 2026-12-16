package RISCV
import chisel3._
import chisel3.util._
import chisel3.util.experimental.decode._
import ControlWord._
object ImmediateOperationTable {
  private val rows = Seq(
    BitPat("b000_???????") -> encode(
      ALUControl = ALUControl.add,
      ALUBSelect = ALUBSelect.immediate,
      RegisterWrite = true
    ),
    BitPat("b001_0000000") -> encode(
      ALUControl = ALUControl.ShiftLeftLogical,
      ALUBSelect = ALUBSelect.immediate,
      RegisterWrite = true
    ),
    BitPat("b010_???????") -> encode(
      ALUControl = ALUControl.SetLessThan,
      ALUBSelect = ALUBSelect.immediate,
      RegisterWrite = true
    ),
    BitPat("b011_???????") -> encode(
      ALUControl = ALUControl.SetLessThanUnsigned,
      ALUBSelect = ALUBSelect.immediate,
      RegisterWrite = true
    ),
    BitPat("b100_???????") -> encode(
      ALUControl = ALUControl.ExclusiveOr,
      ALUBSelect = ALUBSelect.immediate,
      RegisterWrite = true
    ),
    BitPat("b101_0000000") -> encode(
      ALUControl = ALUControl.ShiftRightLogical,
      ALUBSelect = ALUBSelect.immediate,
      RegisterWrite = true
    ),
    BitPat("b101_0100000") -> encode(
      ALUControl = ALUControl.ShiftRightArithmetic,
      ALUBSelect = ALUBSelect.immediate,
      RegisterWrite = true
    ),
    BitPat("b110_???????") -> encode(
      ALUControl = ALUControl.or,
      ALUBSelect = ALUBSelect.immediate,
      RegisterWrite = true
    ),
    BitPat("b111_???????") -> encode(
      ALUControl = ALUControl.and,
      ALUBSelect = ALUBSelect.immediate,
      RegisterWrite = true
    )
  )
  val table = TruthTable(rows, encode(illegal = true))
}
