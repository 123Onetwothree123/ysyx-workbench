package RISCV
import chisel3._
import chisel3.util._
import chisel3.util.experimental.decode._
import ControlWord._
object StoreTable {
  private val rows = Seq(
    BitPat("b000") -> encode(
      ALUControl = ALUControl.add,
      ALUBSelect = ALUBSelect.immediate,
      MemoryValid = true,
      MemoryWrite = true,
      MemoryWidth = MemoryWidth.byte
    ),
    BitPat("b001") -> encode(
      ALUControl = ALUControl.add,
      ALUBSelect = ALUBSelect.immediate,
      MemoryValid = true,
      MemoryWrite = true,
      MemoryWidth = MemoryWidth.halfword
    ),
    BitPat("b010") -> encode(
      ALUControl = ALUControl.add,
      ALUBSelect = ALUBSelect.immediate,
      MemoryValid = true,
      MemoryWrite = true,
      MemoryWidth = MemoryWidth.word
    )
  )
  val table = TruthTable(rows, encode(illegal = true))
}
