package RISCV
import chisel3._
import chisel3.util._
import chisel3.util.experimental.decode._
import ControlWord._
object LoadTable {
  private val rows = Seq(
    BitPat("b000") -> encode(
      ALUControl = ALUControl.add,
      ALUBSelect = ALUBSelect.immediate,
      MemoryValid = true,
      MemoryWidth = MemoryWidth.byte,
      LoadSigned = true,
      RegisterWrite = true,
      WritebackSelect = WritebackSelect.LoadData
    ),
    BitPat("b001") -> encode(
      ALUControl = ALUControl.add,
      ALUBSelect = ALUBSelect.immediate,
      MemoryValid = true,
      MemoryWidth = MemoryWidth.halfword,
      LoadSigned = true,
      RegisterWrite = true,
      WritebackSelect = WritebackSelect.LoadData
    ),
    BitPat("b010") -> encode(
      ALUControl = ALUControl.add,
      ALUBSelect = ALUBSelect.immediate,
      MemoryValid = true,
      MemoryWidth = MemoryWidth.word,
      LoadSigned = true,
      RegisterWrite = true,
      WritebackSelect = WritebackSelect.LoadData
    ),
    BitPat("b100") -> encode(
      ALUControl = ALUControl.add,
      ALUBSelect = ALUBSelect.immediate,
      MemoryValid = true,
      MemoryWidth = MemoryWidth.byte,
      LoadSigned = false,
      RegisterWrite = true,
      WritebackSelect = WritebackSelect.LoadData
    ),
    BitPat("b101") -> encode(
      ALUControl = ALUControl.add,
      ALUBSelect = ALUBSelect.immediate,
      MemoryValid = true,
      MemoryWidth = MemoryWidth.halfword,
      LoadSigned = false,
      RegisterWrite = true,
      WritebackSelect = WritebackSelect.LoadData
    )
  )
  val table = TruthTable(rows, encode(illegal = true))
}
