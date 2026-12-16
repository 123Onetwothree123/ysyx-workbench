package RISCV
import chisel3._
import chisel3.util._
import chisel3.util.experimental.decode._
import ControlWord._
object RegisterOperationTable {
  private val rows = Seq(
    BitPat("b000_0000000") -> encode(
      ALUControl = ALUControl.add,
      RegisterWrite = true
    ),
    BitPat("b000_0100000") -> encode(
      ALUControl = ALUControl.subtract,
      RegisterWrite = true
    ),
    BitPat("b001_0000000") -> encode(
      ALUControl = ALUControl.ShiftLeftLogical,
      RegisterWrite = true
    ),
    BitPat("b010_0000000") -> encode(
      ALUControl = ALUControl.SetLessThan,
      RegisterWrite = true
    ),
    BitPat("b011_0000000") -> encode(
      ALUControl = ALUControl.SetLessThanUnsigned,
      RegisterWrite = true
    ),
    BitPat("b100_0000000") -> encode(
      ALUControl = ALUControl.ExclusiveOr,
      RegisterWrite = true
    ),
    BitPat("b101_0000000") -> encode(
      ALUControl = ALUControl.ShiftRightLogical,
      RegisterWrite = true
    ),
    BitPat("b101_0100000") -> encode(
      ALUControl = ALUControl.ShiftRightArithmetic,
      RegisterWrite = true
    ),
    BitPat("b110_0000000") -> encode(
      ALUControl = ALUControl.or,
      RegisterWrite = true
    ),
    BitPat("b111_0000000") -> encode(
      ALUControl = ALUControl.and,
      RegisterWrite = true
    )
  )
  val table = TruthTable(rows, encode(illegal = true))
}
