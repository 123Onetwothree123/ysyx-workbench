package RISCV
import chisel3._
import chisel3.util._
import chisel3.util.experimental.decode._
import ControlWord._
object SystemTable {
  private val rows = Seq(
    BitPat("b001") -> encode(
      RegisterWrite = true,
      WritebackSelect = WritebackSelect.CSRReadData,
      IsCSR = true,
      CSROperation = CSROperation.ReadWrite,
      CSRImmediate = false
    ),
    BitPat("b010") -> encode(
      RegisterWrite = true,
      WritebackSelect = WritebackSelect.CSRReadData,
      IsCSR = true,
      CSROperation = CSROperation.ReadSet,
      CSRImmediate = false
    ),
    BitPat("b011") -> encode(
      RegisterWrite = true,
      WritebackSelect = WritebackSelect.CSRReadData,
      IsCSR = true,
      CSROperation = CSROperation.ReadClear,
      CSRImmediate = false
    ),
    BitPat("b101") -> encode(
      RegisterWrite = true,
      WritebackSelect = WritebackSelect.CSRReadData,
      IsCSR = true,
      CSROperation = CSROperation.ReadWrite,
      CSRImmediate = true
    ),
    BitPat("b110") -> encode(
      RegisterWrite = true,
      WritebackSelect = WritebackSelect.CSRReadData,
      IsCSR = true,
      CSROperation = CSROperation.ReadSet,
      CSRImmediate = true
    ),
    BitPat("b111") -> encode(
      RegisterWrite = true,
      WritebackSelect = WritebackSelect.CSRReadData,
      IsCSR = true,
      CSROperation = CSROperation.ReadClear,
      CSRImmediate = true
    )
  )
  val table = TruthTable(rows, encode(illegal = true))
}
